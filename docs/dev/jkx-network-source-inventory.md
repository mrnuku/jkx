# Prediction and snapshots

## XC3 settings and client state

CG_LoadDeferredPlayers posts a request. ClientPrediction consumes it once on a forward frame and marks the then-current deferred slots. ClientPredictionThink retains the existing spectator, live pose, stale and AF guards. A local map restart clears the request. No packet fields changed. Check roster churn between scoreboard frame eleven and the next predicted command.

## XC2 shared prerequisites

Academy MP adds three public player bits for accepted ICARUS hull and visibility. The owner and following spectator also receive the absolute hacking deadline and base duration in private player state. Use matching builds on all peers. Outcast keeps its packet layout. Check full snapshot capacity, replay through a delayed solid retry, cancellation, follow changes and pause before live signoff.

## Pending blade eligibility

ReplaySaberWounds now records the evaluated trace damage in each local pending blade command on every reconstruction. The snapshot payload and authoritative wound rules are unchanged. Rebuilding the list before remote pose replay prevents applying an outdated attack window to a new snapshot.

## Active-match spectator reset

The original one-client test at 150 ms entered GAMEREVIEW. A subsequent three-spawn test stayed in WARMUP without a map declaration. The fixture now emits a mapDef for the three-spawn arena and keeps two DM peers active. It checks GAMEON and requested versus actual spectator state before and after the third peer returns and reconnects. At 150 ms delay, 10 ms jitter and 2% loss the reported states were 1/1, 0/0 and 0/0. Both traces recovered full resources and Speed stayed off.

## Player lifetime after lethal Lightning

The shock-respawn check follows authoritative movement, fresh local commands and remote position snapshots across the same life increment. Both delay cases passed with peak baseline 3,084 of 4,096 bits. The test only uses the existing prediction and saber diagnostics.

## Kick impact event

Q4 rejected an implicit punch sample in WriteDecl. Four explicit sound declarations now allow the server to send the selection through the existing sound event. The two-client kick fixture compares both mixer starts against the authority log, without extra snapshot fields.

## First replayed blade sample

The owner keeps both endpoints of the previous native sweep with each pending command. A same-life, active remote pose read at snapshot time now seeds the first unacknowledged sweep. The received wound clocks still retire all acknowledged contacts. No ray or contact is added to the packet. Exclude stale samples, missing ticks and discontinuities.

## Coalesced JK2MP impact delivery

A reliable event records its server contact tick and native client presentation tick. Check each contact, sound request and draw in order. Separate receipts in one presentation tick can overwrite the single flare before drawing. An intervening presentation tick still requires the preceding flash. No network payload changes.

## Remote saber replay on the native prediction clock

JK2MP retains unacknowledged local blade rays and the first body fraction. After a newer remote command changes the approach, ClientPredictionThink samples the replayed hand and hilt and rechecks the guard. Reconciliation rebuilds wound and block deadlines from the three existing snapshot clocks. A corrected return seeks the same clip. No extra wire fields or SP save data are required.

## Approach snapshots during the recoil window

At 150 ms one-way delay with 10 ms jitter and 2% loss, the 21,872 ms clash had moving snapshots at +272 ms on both clients. A repeat at 22,544 ms logged native remote resimulation on the contact tick. Before the 22,894 ms deadline the two peers reconstructed XY (313.54, −1048.67) and (307.08, −1112.79) against rounded server positions (313.5, −1048.7) and (307.1, −1112.8). Earlier passes still held stationary or extrapolated positions. These are movement observations only.

## Sentry removal and native staleness

In the 150 ms destroy run the server killed spawn 77870 at 24,368 ms. On the snapshot timeline, ClientStale released the model and unlinked physics at +0 and +16 ms. These deltas exclude network transit. Client destructors ran later at 27,760 and 27,744 ms before slot reuse for spawn 102446. The fixture checks both stages.

## Sentry removal across slot reuse

The server sends the sentry spawn ID and three world coordinates as a reliable 128-bit event through its owner before removing the deployable. The receiver uses the spawn ID to suppress repeated presentation. In the 100 ms magazine test, entity 48 represented spawn IDs 86064 and 249904 in succession on both clients. Neither client created a gameplay projectile or applied blast damage.

## Personal sentry prediction

JK2MP adds two possession and deployment bits to the matched JKX extension. The largest observed player baseline used 3084 of 4096 bits. The owning client records impulse 62, predicts inventory on the original input and replays pending requests. Only the server creates pas_mp. Each sentry uses a native rigid body snapshot plus owner spawn ID, deployment deadline and aim. The server owns projectiles, damage and removal. Client prediction runs the inherited animated entity update. No SP serialization fields changed.

## Weapon ownership of binocular zoom

Possession and active mode use two bits in the JKX MP extension. Matching client and server builds are required. The existing snapshot weapon slot prevents a pre-switch zoom from overriding the new local weapon. The largest observed player baseline was 3082 of 4096 bits. Both --binoculars cases checked the final five acknowledgements against the original commands. No SP save or native player payload changed.

## Medpac acknowledgement

JK2MP adds one possession bit after impulseSequence in the JKX extension. Use matching server and client builds. Both impaired --bacta runs used at most 3080 of 4096 baseline bits. The owner predicts consumption and reads health from the native player snapshot. Server and observer received no duplicate use. SP saves are unchanged.

## Victim presentation clock

The paired JK2MP module now includes one 32-bit electrifyTime after lightningReady in the player extension. Use matching server and client builds. Native Q4 player payload and campaign saves are unchanged. Each receiver anchors a changed deadline to the received snapshot time and advances it locally. Duplicate snapshots cannot prolong the same shock. The three impaired Lightning runs peaked at 3,079 of 4,096 player baseline bits.

## Lightning presentation ownership

The caster uses the predicted deadline. Observers reuse the gesture clock derived from the last snapshot. New presentation frames issue a single start cue per activation and draw pulses locally. The dedicated server performs target selection and damage. No additional player snapshot bits or SP save fields were introduced.

## Remote command availability in Pit MP

AsyncServer relays commands in the snapshot. AsyncClient marks those commands with zero duplicates and fills later gaps through DuplicateUsercmd. With both prediction and battle logging enabled, JKX_RELAY identifies the received input tick and the current presentation clock during replay. At 150 ms one-way delay, jitter 10 ms and loss 2%, the first observed attack input was 16 ms before the server clash on one peer and 32 ms after it on the other. The first observed forward input was 224 and 240 ms late. Exact simultaneous contact prediction cannot assume an opponent’s unseen movement.

## Held saber command ownership

A negative attack acknowledgement belongs to the command that initiated the cut. ReadHeldMove checks the processed input clock and existing attack rejection bit before filtering older phase snapshots. Only a ready or empty server move can cancel that local attack. A later unacknowledged press and a server reaction are protected. The transient timestamp adds no wire field or save data.

## Confirmed clash feedback

The old held-saber path wrote the impact only into the dedicated process and started a local sound there. JK2MP now uses ServerSendInstanceEvent for the resolved attacker. The 16-byte payload holds player life and three world coordinates. Q4 carries spawn identity and contact time. The receiver rejects a stale life and non-increasing event times for that attacker. No snapshot or save fields were added. Remote flash age uses the client presentation clock during rollback. Mixed builds lack this new JK2MP event. Use matching clients and servers.

## Corrections across return quadrants

A normal return already started on the owner can belong to a strike the server intercepted. The owner tracks that predecessor locally and accepts returns or transitions beginning within the same cut. A different quadrant can then replace the speculative pose. An expired correction stops that recovery and cannot restart the old animation. Save and snapshot layouts are unchanged. The diagnostics retain the source strike, prior move, incoming start and presentation clock.

## Matching recovery clocks

ReadHeldMove accepts an earlier snapshot of the same style and overlapping return or transition. It retimes the matching animation channels in place. Non-overlapping windows and newer strikes retain the stale-command guard. The native policy checks use the rejected 19712 versus 19934 case. At 50 ms a new contact at 21056 corrected both owners from starts 21184 and 21136 to 21056 before the 21406 deadline. This does not address an unknown strike until after the entire recovery has elapsed.

## Simultaneous medium cuts

In the impaired dual strike at 20368 ms the last remote move available at contact was the windup. The clients first reported the remote strike after local frames at 20576 and 20656. The first recoil snapshot had command time 20416 and reached the owner timelines at 20768 and 20720, past the 20718 end. ReadHeldMove drops expired owner poses. Remote observation uses snapshot time. The mutual guard fixture requires both owner poses and both remote poses. This high latency presentation gap remains open.

## Saber launch replay

The MP player caches launch velocity and its time for command replay. The first launch samples the target once. Replaying a corrected frame uses the cached velocity at the move start. Neither field is transmitted. The aerial fixtures compare one launch per owner and server, the command-frame apex, the move interval and the observer clip for two-client tests.

## Lunge prediction

The held controller supplies move, start and end across a correction. Apply movement restrictions only after the launch tick and before expiry. Reapply the horizontal launch in EndMove on the original replay command. No extra snapshot fields. The unobstructed Pit MP fixture compares sampled Y and Z for every observed new frame during the lunge.

## Block deadline replay

saberTraceCommand_t now records misses, hits, body parries and direct clashes separately. After snapshot acknowledgment, replay derives block time from the restored attack and idle clocks and the server loadout. This prevents a corrected idle sample from triggering a strike-only body recoil. No new message fields or campaign save fields. The policy test restores the rank-two deadline 314 from time 164, retains 91 for a rejected or idle body strike and reaches 670 on a rank-one clash at 420.

## Held contact deadlines

The JKX multiplayer player extension adds three 32-bit clocks after predicted command state. Both peers require the updated module. Native idPlayer snapshots and campaign saves keep their formats. New frames sample the blade pose. On correction, jkxMultiplayerPlayer::ReadFromSnapshot removes acknowledged samples and replays only the remaining timing decisions using saberTraceCommand_t::Replay. A bounded list stores 64 sweep decisions and clears on lifetime change, respawn, spectator transition and death. No old pose is traced again and replay cannot apply damage. The server owns health, target acceptance and the block deadline. A client can still disagree about the target or a random defense until corrected.

## Duel release presentation during rollback

The first extended clockwise run exposed repeated unlocks after local playback ended. Client 1 decoded the same winner eight times and the loser five times as older snapshots arrived. ReadLock now consumes an expired release without starting it or its embedded held move again when the client presentation clock has passed the deadline. The staged harness checks every release and both full-body poses on both clients. It also checks the exact two hand transitions on the server and losing owner.

## Local held-blade response

ClientPrediction collects current posed blades on the leading tick. ResolveContacts takes a client-only branch after actor updates and before event delivery. A deterministic local bounce can start immediately using the same body and guard geometry. Damage passes, effects, lock draws, unpredictable rank tests and decisions for the opponent remain authoritative. JKX_HELD_ACK distinguishes predicted motion from later snapshot correction. No new snapshot fields.

## Outcast moving opponents during replay

The local player uses the native Q4 remote movement replay while tracing a thrown blade. Automatic net_mpPredictMode (-1) permits 32 extra ticks for JK2MP, covering 512 ms at 16 ms ticks. Other variants retain zero extra ticks. Explicit 0 and 1 retain legacy and configured-budget behavior. RemotePredictionTics supplies both movement and the server rewind advertisement. No snapshot field changed. The native lag compensation fixture exercises entry, exit, legacy and manual selection alongside 14 negative controls.

## Knockdown phases

JK2MP retains separate three-bit and one-bit hand delta fields and the existing deadline. Previously assigned incoming counter and choke codes retain their high bit. Newly assigned values carry the knockdown cause and full-body recovery to observers. Both peers need the new gesture definitions. No Q4 player payload or SP save change.

## Player kick delivery

The contact client number is transient within CheckGroundJump. Only the server calls ForceKickFlip. Existing Q4 health and velocity replication and the JKX hand deadline carry its result. No new snapshot field. Two-client --kick peak baseline measured 2984 of 4096 bits.

## JK2MP revoked selection

During Pull, the server acknowledged frame 629 while the predicted selection waited for 630. Each later snapshot reported ideal slot 7, but the client fired slot 1 after losing it. ReadFromSnapshot now honors the authoritative selection when JKX MP no longer owns its predicted slot. The ordinary pending-selection gate remains for owned weapons. The existing inventory bits and item snapshots carry the result without extending the wire layout. This check covers revoked ownership specifically.

## Explosive cooldown ownership

Slots 8–11 append one JK2MP shot-validity bit alongside the alternate-fire bit. A no-ammo switch can advance the deadline independently. Previously the observer received a valid detonation at snapshot 35728 with deadline 36112 and then dropped it at predicted time 36112. The snapshot clock now tests freshness once. The receiver deduplicates by deadline. Use matching JKX game modules on both ends.

## Authoritative JK2MP charge mounts

The JKX charge subclass appends a mounted bit and, while attached, the server arming deadline and native compressed world quaternion (129 bits total). Particle snapshots already carry the origin. First visibility can occur after impact, so synchronized JK2MP launches reapply the received physics after launch initialization. The base payload and campaign saves are unchanged. Both endpoints require the updated JKX module.

## Explosive command acknowledgement

The JK2MP extension carries the owner’s planted-pack flag and an alternate-fire bit for slots 8 through 11. The base player payload and campaign saves are unchanged. Both peers need the same JKX build. A local detpack command retains the planted state and deadline until processedCommandTime acknowledges the command. Detonation has no ammo debit and cannot rely on ammoPredictTime. The largest observed player baseline was 2951 of 4096 bits.

## Remote rocket feedback

The JK2MP player extension adds one alternate-fire bit when the serialized slot is 8. The observer consumes the confirmed active rocket deadline once on its weapon instance. Remote input alone could miss the release animation when the snapshot installed the cooldown first. The owning client still predicts locally. The native Q4 player payload and SP save layout remain unchanged. JKX peers must use matching builds.

## Held input rejection

The JK2MP player extension adds two rejection bits immediately before jumpHeld. Both ends require the same JKX build. The base Q4 player payload and SP saves are unchanged. The largest observed baseline during the dedicated rejection fixture used 2950 of 4096 bits.

## Command eye position and per-viewer deception

A static rank-one trace missed at Z 284.25 on the client while the server hit at 260.25. idPlayer::GetEyePosition selected the smoothed render origin. CommandEyePosition now uses native physics origin and eye height for MP aim, steering and thrown guard height. The JKX MP snapshot replaces the single target with a 32-bit viewer mask and adds the cancellation deadline. Spawn IDs stay server-side. Both peers need the updated module.

## Duel contest snapshot

The JK2MP held move transmits a 3-bit lock pose. A bound pair carries a spawn ID, server deadline, animation-relative frame and two-bit tap count. Otherwise a 3-bit release identifier selects a local clip and a nonzero release carries its expiry. ReadLock consumes the payload even before a weapon is bound. Paired clients follow server frames without applying a second force impulse. This extends only the JKX MP player payload and needs matching builds on every peer. The largest observed Duel baseline used 2,926 of 4,096 bits.

## JK2MP flight snapshots

JKX appends launch, turn and steering times in milliseconds, rank, return state, world-space origin, velocity and yaw to the MP player state. The two world-space trajectory keys persist through the 300 ms catch cooldown so remote rendering can interpolate missed phases. The server stamps the guard move and contact time once. Clients deduplicate the visual reaction by that time. No separate predicted entity is spawned. Wound cooldown remains server-only. Clients and server must use matching JKX modules. The largest observed baseline in the [flight fixture](jkx-mp-sourcemap.md) was 3324 of 4096 bits. The inherited player payload and campaign saves are unchanged.

The entity appends [`jkxMultiplayerPlayer::WriteToSnapshot`](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteToSnapshot") after the SDK payload. [`jkxMultiplayerPlayer::ReadFromSnapshot`](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") restores deadlines before [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") replays local movement. [`jkxMultiplayerPlayer::PredictImpulse`](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PredictImpulse") records reliable input and [`jkxMultiplayerPlayer::RunHeldPowers`](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::RunHeldPowers") handles button state.

## JKX network player

jkxMultiplayerPlayer appends its own typed state after idPlayer serialization. SpawnToPoint resets the life and command baseline. The initial extension uses 138 payload bits before delta overhead. Release compilation passed. The later [network player](../../src/game/jkx/mp/Player.cpp) includes resources, deadlines and held saber state. The largest full entity baseline observed with the local player payload was 2602 bits out of 4096 including the last non-duplicated command timestamp. The client uses that timestamp for native inventory, custom reserve and firing deadline reconciliation. This is measured before packet delta compression.

## Multiplayer prediction ownership

CG_PredictPlayerState (JK2MP cg_predict.c:568, Academy cg_predict.c:927) replays commands after authoritative player state. Q4 AsyncClient already runs both catch-up and snapshot-only replay. Restore extra state with the network entity before LocalClientPredictionThink. Academy also predicts vehicle movement (cg_predict.c:1370), requiring separate owner, mount and dismount reconciliation.

Compare the player command replay in CG_PredictPlayerState with Q4 client prediction. Preserve Q4 snapshot encoding and server authority. See [loopback results](jkx-mp-sourcemap.md) for tested costs, strike timing and unresolved actions.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

## Academy multiplayer specialization

Both SP variants restore campaign state. JK2MP appends player prediction to the native snapshot. JK3MP requires an independent player definition and symmetric command replay before additional equipment state can be accepted. Academy CG_PredictPlayerState replays commands after the acknowledged player state.
The initial extraction centralizes the player definition lookup for spawn and inventory reset. JK2MP retains player_outcast_mp. The Release build and combat-policy and saber-sweep fixtures passed before and after extraction. This does not qualify network replay.

Academy MP selects player_academy_mp on first spawn and [respawn](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint"). Its initial rig uses the converted Jaden model with SP customization disabled. Posed collision, the model setup guard and eye smoothing follow the multiplayer subclass. The inherited JKX payload remains unchanged. This establishes no Academy-specific snapshot, prediction, team power or equipment replication coverage.

In ordinary FFA codemp ClientSpawn gives a proficient player the saber first. WP_MELEE shifts the pistol disable bit from 3 to 4. The native policy fixture checks that difference, the Outcast pistol preference and the no-pistol fallback. The Academy slot 12 definition names melee. Its execution still needs verification. The loopback harness accepts --academy-spawn with one to four clients and checks spawn inventory and movement on the server and each local client.

## Academy FFA loopback

Both MP clients in Raven's sources replay user commands through movement prediction. Neither SP variant has this network obligation. In Academy, CG_PredictPlayerState invokes Pmove before CG_TouchTriggerPrediction. In JKX, AsyncClient advances its snapshot cursor through buffered commands and Game_network calls the multiplayer [prediction hook](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ClientPredictionThink"). The native scheduler owns replay. Trigger handling and Academy-specific cooldowns need separate evidence.

At 40d99a476 a single localhost player entered jk3/ffa2 and moved from (-3664, 2768) to (-3664, 2677.2) on both sides. Four isolated clients then joined one server at each of two configured impairment settings. The 100 ms run showed matching settled XY positions and missing surface light images. Publication now includes those images. At 150 ms with jitter 10 and drop 1, all four clients showed forward commands and matching settled XY positions at logged precision, with no missing arena light images. The clients recorded 3,946, 2,863, 1,705 and 511 distinct life/frame pairs each seen both as new commands and on replay. All slots started with weapon bits 5 and 100 blaster ammo.

Use tools/tests/jkx_mp_prediction.py with --academy-spawn ffa2 --clients 4 --latency 150 --jitter 10 --drop 1 and the local --q4 and --x paths and display offset. These are connection and short movement checks only. Logs include null-joint warnings for some pickup world models. Combat, presentation, rejected input, respawn, reconnect and complete matches remain unqualified.

The 100 ms JK2MP Pit regression passed. Server and client agreed on jump frame 606, apex 403.97, Force energy 70, E-11 reserve 294 and two saber strike windows. The largest observed baseline was 3,084 of 4,096 bits. The snapshot size log was still restricted to Outcast in this build.

### Snapshot capacity and jump evidence

The diagnostic in Game_network now measures both JK MP variants without adding payload fields. With one FFA2 client at latency 100, jitter 10 and drop 1, the largest observed state used 3,084 of 4,096 bits. Client and server agreed on jump frame 998 and world apex Z 380.19 after a 100 ms upward command. This tests the existing jump and snapshot path. It does not bound future Academy loadouts or qualify retail acrobatics. The four-client runs above predate this extra assertion.

At 226c3c4f9 the extended four-client test (latency 150, jitter 10, drop 1) matched server/client launch frames 945, 2192, 3516 and 4831, with world apex Z values 536.19, 88.19, 188.19 and 624.10 respectively. All four baselines peaked at 3,084 of 4,096 bits. A subsequent zero-impairment client matched frame 817 and apex Z 184.19 after staging the missing reflection faces. The remaining 25 null-joint messages concerned weapon pickup meshes, so the model presentation check remains open.

### Academy Force loadout replication

[Snapshot write](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteToSnapshot") and [restore](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") add one side bit and eighteen two-bit ranks only in JK3MP, ahead of the replay state. Use matching Academy server and client builds. Native Q4 transport and JK2MP payload ordering are unchanged. Version rejection for mismatched Academy clients remains open.

FFA2 with four clients at latency 100, jitter 10, drop 1 matched all four authoritative allocations on their owning clients. Default, mixed dark, no offense and mixed light requests produced weapon masks 5, 5, 4097 and 5. Largest observed baseline was 3,121 of 4,096 bits. Jump frames 992, 2238, 3539 and 4824 agreed with their clients, including the measured apex for each. This covers admission and rank transport, not remote power execution.
The JK2MP Pit regression at latency 100 retained the 3,084-bit baseline and matched jump frame 593, Speed energy 25, E-11 ammo 294 and move 6 at 18,720–19,020 ms.

### Academy Duel standings

The native competition snapshot already publishes wins. Academy Duel adds losses using the same seven-bit range in the [player snapshot](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::WriteToSnapshot") before the Force loadout. Counts saturate at the Q4 limit of 100. This requires matching Academy Duel builds. Neither SP nor JK2MP consumes the field. The staged duel8 forfeit run reached 3,178 of 4,096 player bits. All three clients retained their own records across the round restart. Remote visibility outside the player snapshot set remains unverified. The two-client FFA2 combat regression at 100 ms retained the 3,171-bit baseline. JK2MP Pit retained 3,084 bits and matched all three charge releases on server and client.

### Academy hilt snapshots

Retail client info carries st, st2, c1 and c2 alongside player state. Q4 supplies player ownership and delta transport. The JKX [snapshot reader](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") decodes the approved pair before restoring predicted stance. Two four-bit hilt identities and two three-bit colors are followed by the prediction payload. Academy alone widens the stance, queue and held-move style from two to three bits. A two-client FFA2 run measured 3,138 of 4,096 bits. Both peers need the same Academy build. Explicit mismatch rejection remains open.

FFA2 with four clients at 100 ms also peaked at 3,138 bits. Owners matched the server's dual, staff and fast attack phases. The player without saber proficiency used the pistol. Outcast Pit retained the 3,084-bit baseline and medium → strong → fast cycle.

Academy now sends one second-blade flag after the hilt pair and colors, restoring the mask before command replay. FFA2 --academy-hilts peaked at 3,139 of 4,096 bits with two clients at 100 ms. Outcast does not serialize this flag.

Academy Seeing adds a 32-bit expiration time after Mind Trick, restored before impulse replay. The 100 ms two-client baseline reached 3,171 of 4,096 bits. Both peers must use the matching Academy layout. JK2MP skips the field.

### Academy Power Duel seats

The replicated server setting `si_powerDuel` selects the extra contender byte only for casual JK3MP Duel. [ReceiveState](../../src/game/mp/Duel.cpp "rvDuelGameState::ReceiveState") validates the entire 19-byte state before committing it. Ordinary Duel retains 18 bytes. The native ranking fixture rejects duplicate, out-of-range and missing third seats and checks JK2MP and managed exclusion. Four clients on duel8 reported identical seats at 100 ms. Matching builds are still required. The initial admission stage left player snapshots unchanged.

The subsequent elimination stage carries the authoritative spawn cap in ten bits after Duel losses for Power Duel only. [ReadFromSnapshot](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot") updates both inventory and the value reused by userinfo processing. The four-client round fixture observed 3,188 of 4,096 player bits and a returning lone winner at 144/144. Ordinary Duel and JK2MP skip this field.

Power Duel adds two role bits after the health cap so a queued player can query the server-approved selection. The four-client role test observed 3,190 of 4,096 player bits. [ServerReceiveEvent](../../src/game/jkx/jk3mp/DuelTeam.inl "jkxMultiplayerPlayer::ServerReceiveEvent") accepts one byte for a role request after Q4's sender and spawn identity checks. Replay does not submit console requests. Other modes omit the extra bits.

## Academy command lifetime

The earlier Academy bootstrap limits describe the first loopback run. The active multiplayer subclass now calls native local prediction for both titles. [Move](../../src/game/Player.cpp "idPlayer::Move") runs BeginMove, native physics and EndMove in that order. JKX owns the command decisions and Q4 integrates the buffered movement. This split covers the on-foot role of codemp PmoveSingle independently of vehicle replay or speculative weapon effects.

On re-entry through SpawnFromSpawnSpot, [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") clears grip and lightning, replaces prediction state and increments the player lifetime. A committed stance can survive. Pending inputs cannot use the old lifetime. Compare Academy SetTeam and ClientBegin for team re-entry. This is a source finding, with reconnect and impaired spectator transitions still requiring an Academy run.

## Outcast multiplayer reconciliation

Outcast CG_PredictPlayerState runs CG_TouchTriggerPrediction after movement. Item prediction can be disabled. Teleports and jump pads have separate tests. In [local prediction](../../src/game/Player.cpp "idPlayer::LocalClientPredictionThink") the active player touches items, whereas spectators touch multi-triggers. [Pickup](../../src/game/Item.cpp "idItem::Pickup") returns on a client before the ordinary grant. Touch detection therefore does not establish a predicted grant or jump pad response.

Both multiplayer variants bracket native integration with BeginMove and EndMove. This narrow outcome is complete even though the full PmoveSingle event sequence remains partial in the function comparison.

## Four-way network ownership

This is a source review of Raven 85f5846 and d71d53e, OpenJK 260c59c2 and JKX against openQ4 9453fe45b. The SP games have no remote command stream. JK2MP has no OpenJK counterpart in this comparison. Earlier dated traces retain their original scope. Checks proposed below are for later qualification.

Read each network heading as the suffix of its register ID. Where one responsibility has two MP blocks, the register separates the source entry points by their destination. Assembly of a temporary pmove state and transmission of a Q4 snapshot are separate operations.

### Network academy-owner

**JK3MP** ClientSpawn rebuilds the player while preserving session choices. JKX SpawnPlayer selects GetSpawnClassname for human slots and SpawnToPoint rereads the variant definition. ClientPredictionThink delegates buffered commands to Q4. The ordinary Academy path selects player_academy_mp and restores ranks and saber data before command replay. This does not cover every OpenJK Siege class override. Compare a human respawn with a changed pending loadout and a restricted class.

network.academy-owner.mp.1 covers the human definition and life reset. Roster bots can supply their own definition before SpawnEntityDef. The second block covers player prediction, independent of piloting.

### Network command-replay

**JK2MP, JK3MP** CG_PredictPlayerState discards commands covered by the snapshot or from a previous restart, runs movement and predicts trigger contacts. The Q4 async client advances its snapshot frame cursor and calls ClientPrediction. JKX updates local bolts on new frames and rebuilds remote saber contact on replay. The Q4 local path touches items for a live visible player and multi triggers for spectators. This does not establish Raven push trigger prediction. Compare crossing a push volume and a corrected blade hit before the next snapshot.

network.command-replay.mp.1 follows [the native replay loop](../../src/framework/async/AsyncClient.cpp#L3326) into Game_network. OpenJK adds pmove_float to the Academy setup. Q4 owns its simulation clock and physics. The historical FFA evidence does not establish matching trigger or recoil decisions.

The A1 [local pickup path](jkx-weapon-source-inventory.md#a1-local-arena-pickup-prediction) supersedes the earlier server-only item finding for eligible arena items. Native player snapshots restore weapon bits before replay. Both variants reapply a speculative weapon at most once per snapshot and track the cosmetic cue independently. The item receipt may arrive before the item snapshot. Matching local feedback is suppressed without consuming another player's event. The overall trigger and recoil outcomes remain partial.

### Network vehicle-replay

**JK3MP** CG_Piloting requires a nonzero vehicle number and a current owner equal to the predicted client. CG_PredictPlayerState runs a separate vehicle move outside intermission, restricts input during talk and attaches passengers separately. OpenJK retains the owner check. JKX has no replicated pilot state or second movement replay. After MP seating exists, switch pilot and passenger between snapshots and check that only the owner steers.

No target block exists. SP controller handoff is described in the [vehicle inventory](jkx-vehicle-source-inventory.md#vehicle-boarding). A seat alone does not provide command reconciliation.

### Network snapshot

**JK2MP** Outcast clears each temporary client state and calls CG_EntityStateToPlayerState before assigning bgClients. Q4 restores player physics first. JKX decodes prediction and guard state, drops acknowledged samples and rebuilds pending wounds. Raven supplies origin, velocity, angles and mind trick fields through temporary player states. JKX reads persistent entity state instead. Check remote concealment and lock pose after correction independently of packet decoding.

**JK3MP** Academy defines CG_EntityStateToPlayerState but populates player and NPC fields inline in CG_PredictPlayerState. OpenJK retains that split. JKX reads the base player, Academy loadout and sabers, then prediction and guard state. The Academy helper is a dormant comparison point. The live loop copies animation, lock and saber fields directly. Check a remote stance change during a corrected attack and do not infer NPC or vehicle state coverage from the player extension.

network.snapshot.mp.1 maps field reconstruction, including the dormant Academy helper as a field comparison only. Raven explains the Academy inline copy as avoiding repeated pointer assignments in a hot loop. That rationale does not require the SDK to recreate the temporary array.

### Network rejoin

**JK2MP** SetTeam updates the session and calls ClientBegin after user information changes. ClientBegin reaches ClientSpawn. Q4 has distinct initial connection, team switch and spectator exit paths. ServerSpectate(false) requests a spawn and JKX increments life before resetting pending actions. Compare stale clash events and powerups on rejoin. A team switch alone is not proof of a new life.

**JK3MP** Academy SetTeam can suppress ClientBegin with g_preventTeamBegin. OpenJK additionally preserves PERS_SPAWN_COUNT across the ClientBegin reset. JKX separates team bookkeeping from the actual SpawnToPoint reset. The life counter advances on spawn. Academy CTF also resets initial spawn selection on a team change. Compare delayed team activation and immediate rejoin for a single reset and rejection of old clash events.

network.rejoin.mp.1 covers team bookkeeping. The second block includes two ways to start a life. ServerClientBegin creates the slot and announces the spawn ID. ServerSpectate(false) uses SpawnFromSpawnSpot even when the flag did not change.

### Network solids

**JK2MP** Outcast uses the next snapshot unless teleporting, splits item and trigger lists from solids, then traces the world and nearby entities. Q4 uses linked clip models, pass-entity filtering and masked contents queries. The inherited collision route supplies blocking and point contents without rebuilding the Raven array. Check a moving brush crossing a water volume and keep touch prediction separate.

**JK3MP** Academy also inserts a local player box because the server omits that client entity and filters owner and vehicle exclusions in entity clipping. OpenJK removes console-specific branches while preserving the owner checks. Q4 queries linked shapes. Q4 provides the on-foot collision route. No matching prediction of a mounted owner is established. Compare crouched hull and owned projectile exclusions with world and brush contents.

The four network.solids MP blocks follow the candidate filter, entity sweep, world sweep and contents query respectively. SlideMove passes the player as the excluded entity. SetWaterLevel probes multiple heights. The Academy fixed-size self box is a snapshot workaround and should not replace a linked Q4 hull.

### Network remote-pose

**JK2MP, JK3MP** CG_InterpolatePlayerState handles demo or follow playback and local prediction bypass. It can take fresh angles, rejects interpolation over teleports and wraps the bob counter. Q4 dispatches followed clients down the local branch and predicts other clients within its remote budget. The remote movement branch does not implement the Raven follow interpolator. Compare demo follow, spectator handoff and a teleport between snapshots for stale angles or position blending.

network.remote-pose.mp.1 maps a dispatch comparison. The earlier Outcast implementation credit concerns native smoothing only. Academy also takes the grabAngles path for E-Web use. OpenJK retains that decision while removing Xbox split-screen handling. Do not equate NonLocalClientPredictionThink with the local no-prediction branch.

### Network command-events

**JK2MP, JK3MP** Both Raven wrappers enqueue a predictable event, supplying zero or the caller parameter. JKX records new local impulses by life, frame and sequence. Native entity events deliver server results with action-specific payloads. A sentry explosion resolves a spawn ID and point. A clash rejects old lives and non-increasing times. Neither payload implements the full predictable event ring. Check parameterized fall or roll events separately from a replayed clash.

network.command-events.mp.1 compares the delivery boundary, not a one-to-one encoding. Academy PM_AddEventWithParm carries the landing delta. OpenJK retains both wrapper semantics. ClientReceiveEvent delegates unknown IDs to idPlayer.

### Network command-rng

**JK2MP, JK3MP** PM_irand_timesync advances cmd.serverTime through Q_random. The shared bounce path starts idRandom from cmd.gameTime, advances only while the requested quadrant equals the start and scales the low sixteen seed bits. The client and authority use AttackBounce, but a fresh local seed does not demonstrate the same draw history across chain and attack decisions. Compare a repeated quadrant after a prior chain draw in one command.

network.command-rng.mp.1 covers the bounce choice in ResolveContacts and its speculative counterpart. The release helper and OpenJK scale a half-open range for these non-negative quadrant draws. A common helper does not establish common callers or chain limits.

### Network command-phases

**JK2MP** Outcast PmoveSingle samples water and duck state before the ground trace, drops timers and repeats ground and water checks after movement before weapons and footsteps. JKX brackets native physics with BeginMove and EndMove. The JKX gates cover disabled input, saber restrictions and sustained powers. EndMove checks launch or walkable support after movement. Check one command combining release, landing and weapon input. The bracket does not establish all event ordering.

**JK3MP** Academy adds mounted weapon gates before weapon execution. OpenJK also clears simultaneous attack and holdable buttons at command entry. JKX runs rejection, saber restrictions and active powers before native physics, then launch and support checks. Raven d71d53e lacks the added OpenJK attack and item cancellation. JKX impulses have a separate path. Compare simultaneous primary or alternate fire and item use before adopting that change. Mounted gates depend on vehicle replay.

network.command-phases.mp.1 maps the shared [Move](../../src/game/Player.cpp "idPlayer::Move") hooks. The two functions are called on opposite sides of RunPhysics. Returning early from BeginMove does not by itself cancel native physics.

### Network integrate

**JK2MP, JK3MP** Raven Pmove rejects backwards time, limits backlog to one second and slices commands at pmove_msec or at most 66 ms. It restores upmove to 20 for a held jump between slices. Q4 advances the buffered simulation frames and integrates the native timestep. This is a native scheduling replacement. Compare jump hold and falling-to-death input across a long stalled command. A matching displacement alone cannot establish equal substep or event counts.

network.integrate.mp.1 maps the physics consumer. Raven explicitly splits long commands to limit frame-rate dependence. OpenJK retains the Academy loop. The async frame cursor in network.command-replay owns replay cadence in Q4.

## Consolidated discovery scope

### Scope network-password-advertisement

**Publish password requirements after server settings change** · `network.password-advertisement`

CheckCvars observes g_password modification count and updates g_needpass. ClientConnect authentication and player snapshot reconstruction are independent.

- **JK2SP** · excluded · Outcast local campaign startup does not advertise a multiplayer server.
- **JK2MP** · applies · Outcast advertises no requirement for empty or case-insensitive none passwords. `game/g_main.c:CheckCvars`
- **JK3SP** · excluded · Academy SP transitions do not refresh a server-browser password indicator.
- **JK3MP** · applies · Academy also replaces percent characters with periods before publishing the requirement. `game/g_main.c:CheckCvars`

Discovery evidence in [match lifecycle discovery](jkx-modes-source-inventory.md#match-lifecycle-discovery).

### Scope network-siege-teammate-stats

**Send visible teammate stats to eligible Siege classes** · `network.siege-teammate-stats`

G_RunFrame grants CFL_STATVIEWER a one-second update deadline. G_SiegeClientExData checks team and PVS before sending health, maximum health and current ammunition independently of modes.team-status.

- **JK2SP** · excluded · Outcast SP NPC allegiance is unrelated to Siege stat recipients.
- **JK2MP** · excluded · Outcast Saga and ordinary team overlays lack the Siege stat-viewer class flag.
- **JK3SP** · excluded · Academy campaign teammates have no Siege class network update.
- **JK3MP** · applies · Academy Siege class holders receive periodic visible-teammate data through G_SiegeClientExData. `game/g_saga.c:G_SiegeClientExData`

Discovery evidence in [client death and team discovery](jkx-combat-source-inventory.md#client-death-and-team-discovery).

### Scope network-special-broadcast

**Expand snapshot recipients for the Master and Force Sight** · `network.special-broadcast`

G_UpdateClientBroadcasts selects additional viewers by range and field of view. Native Game_network spectator PVS exemptions and network.snapshot reconstruction address different decisions.

- **JK2SP** · excluded · Outcast campaign visibility has no multiplayer broadcast mask.
- **JK2MP** · applies · Outcast updates special broadcast recipients for Jedi Master and active FP_SEE after handling client commands. `game/g_active.c:G_UpdateClientBroadcasts`
- **JK3SP** · excluded · Academy SP Force Sight presentation does not select remote snapshot recipients.
- **JK3MP** · applies · Academy checks the subject’s Master state and each observer’s FP_SEE when building recipients. `game/g_active.c:G_UpdateClientBroadcasts`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

### Scope network-stale-commands

**Move a client with stale command timestamps to spectators** · `network.stale-commands`

G_CheckClientTimeouts compares level time against the last command timestamp, independently of unchanged input. network.rejoin concerns predicted state after returning to play.

- **JK2SP** · excluded · Outcast SP command processing lacks a server spectator timeout.
- **JK2MP** · applies · Outcast G_RunFrame checks g_timeouttospec and exempts existing spectators before SetTeam. `game/g_active.c:G_CheckClientTimeouts`
- **JK3SP** · excluded · Academy campaign command delays cannot change a client to TEAM_SPECTATOR.
- **JK3MP** · applies · Academy forces spectator mode when the command age exceeds the configured seconds converted to milliseconds. `game/g_active.c:G_CheckClientTimeouts`

Discovery evidence in [native active client discovery](jkx-player-source-inventory.md#native-active-client-discovery).

## Retail-first discovery

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `player.mp-taunt` · JK3SP × 1 · `G_SetTauntAnim`. Academy SP ClientCommand invokes G_SetTauntAnim despite the mp-taunt ID. Free torso, legs, weapon and lock state gate the request before hilt or stance animation selection. The registered retail relationship is unresolved.

### Retail first netplay

Trace game rules and client protocol consumers independently. Native snapshot delivery cannot establish retail scoring, command acceptance or team policy.

- new `network.skeletal-trace` · JK3MP × 1 · `CG_G2Trace`. Ghoul2 refinement in crosshair scans and third-person occlusion checks supplements the client collision trace.
- supporting `network.command-replay` · JK3MP × 1 · `CG_PmoveClientPointerUpdate`. CG_Init supplies predicted client references to pmove before movement replay.
- supporting `network.command-replay` · JK2MP × 1, JK3MP × 1 · `CG_TouchItem`. CG_TouchTriggerPrediction considers local pickup touch before authoritative confirmation.
- supporting `network.snapshot` · JK2MP × 4, JK3MP × 4 · `CG_ReadNextSnapshot`, `CG_ResetEntity`, `CG_SetInitialSnapshot`, `CG_SetNextSnap`. CG_ProcessSnapshots selects initial and following states, resetting entity interpolation when CG_TransitionEntity detects discontinuity.
- excluded · JK3MP × 1 · `Cmd_TeamTask_f`. The Academy teamtask command table entry is commented out in OpenJK. [D3 communication](jkx-modes-source-inventory.md#d3-communication) supersedes the exclusion for the active Raven release command.
- excluded · JK2MP × 7, JK2SP × 14, JK3MP × 18, JK3SP × 15 · `CheatsOk`, `Cmd_KillOther_f`, `UserSpawn`. Developer and cheat commands bypass ordinary client inputs, inventory grants or mission activation. Presence in ClientCommand alone is not gameplay equivalence.
- new `systems.client-commands` · JK2MP × 4, JK2SP × 4, JK3MP × 5, JK3SP × 4 · `ClientCommand`, `SanitizeString`, `cmdcmp`. ClientCommand identifies a client request and resolves argument text and recipients for the command handlers. This is independent of movement input.
- supporting `bots.join` · JK3MP × 1 · `Cmd_AddBot_f`. Reject addbot issued by an Academy game client. Server-side administration remains separate.
- new `modes.team-change` · JK2MP × 2, JK3MP × 2 · `BroadcastTeamChange`, `Cmd_Team_f`. Validate a requested team switch and broadcast the resulting team or spectator transition.
- supporting `modes.team-vote` · JK2MP × 2, JK3MP × 3 · `Cmd_CallTeamVote_f`, `Cmd_TeamVote_f`, `G_TeamVoteLeader`. Route the team ballot and leadership proposal through team-only election checks.
- new `modes.vote-kick` · JK3MP × 2 · `G_VoteClientkick`, `G_VoteKick`. Resolve a valid client slot or matching name before queuing a kick vote.
- new `modes.vote-map` · JK3MP × 4 · `G_VoteGametype`, `G_VoteMap`, `G_VoteMapRestart`, `G_VoteNextmap`. Validate arena and mode requests or prepare nextmap and restart commands before voting.
- new `modes.match-vote` · JK2MP × 2, JK3MP × 7 · `Cmd_CallVote_f`, `G_VoteFraglimit`, `Svcmd_ToggleAllowVote_f`. Check permitted vote commands, ballot eligibility and rule-limit changes separately from team votes.
- new `modes.spectator-follow` · JK2MP × 2, JK3MP × 4 · `Cmd_FollowCycle_f`, `Cmd_FollowNext_f`, `Cmd_FollowPrev_f`, `Cmd_Follow_f`. Select or cycle valid follow targets with explicit direction and spectator state.
- new `force.mp-validation` · JK2MP × 1, JK3MP × 1 · `Cmd_ForceChanged_f`. Reinitialize a spectator build immediately or notify an active player about delayed configuration changes.
- new `modes.suicide` · JK2MP × 1, JK3MP × 2 · `Cmd_Kill_f`, `G_Kill`. Apply match and spectator restrictions before resolving an intentional self-kill.
- new `modes.voice-command` · JK2MP × 5, JK3MP × 1 · `Cmd_VoiceCommand_f`, `Cmd_Voice_f`, `G_VoiceTo`. Route Outcast team, tell or taunt cues and Academy team voice events separately from text chat.
- new `modes.chat` · JK2MP × 5, JK3MP × 6 · `Cmd_GameCommand_f`, `Cmd_Tell_f`, `G_SayTo`. Route text or fixed command messages to all players, allies or an addressed client.
- excluded · JK2MP × 2, JK3MP × 2 · `Cmd_MapList_f`, `Cmd_Stats_f`, `Cmd_Where_f`. User-requested map, position or statistical output only. No vote, movement or score mutation.
- new `modes.team-task` · JK2MP × 1 · `Cmd_TeamTask_f`. Store the Outcast team task in userinfo and notify the client-info consumer.
- new `network.scoreboard-rows` · JK2MP × 1, JK3MP × 1 · `DeathmatchScoreboardMessage`. Encode the scoreboard rows for clients requesting current standings.
- supporting `modes.duel-result` · JK2MP × 1 · `G_GetDuelWinner`. Find the duel winner from current participants before publishing results.
- supporting `modes.private-duel` · JK2MP × 1, JK3MP × 1 · `G_OtherPlayersDueling`. Reject a concurrent private duel when another pairing is already active.
- supporting `modes.power-duel` · JK3MP × 1 · `G_PowerDuelCheckFail`. Compare lone and paired occupancy against the requested role before allowing admission.
- supporting `modes.siege-class` · JK3MP × 1 · `G_TeamForSiegeClass`. Resolve which team can select the supplied class.
- new `saber.grapple` · JK3MP × 1 · `TryGrapple`. Check stance, equipment and animation availability before initiating a melee grapple.
- new `network.address-filter` · JK2MP × 7, JK3MP × 8 · `AddIP`, `Svcmd_AddIP_f`, `UpdateIPBans`. Parse address filters and update the server ban list before admitting packets.
- excluded · JK2MP × 1, JK3MP × 1 · `Svcmd_EntityList_f`. Administrative entity listing independent of simulation.
- new `modes.team-change` · JK2MP × 1, JK3MP × 1 · `Svcmd_ForceTeam_f`. Resolve a client for an administrative team change before SetTeam.
- new `modes.chat` · JK3MP × 1 · `Svcmd_Say_f`. Server console chat enters the broadcast path independently of player identity.
- supporting `presentation.mover-view` · JK2SP × 1, JK3SP × 1 · `CG_OnMovingPlat`. Camera damping checks whether the player is moving with a platform.
- supporting `player.view-input` · JK2SP × 2, JK3SP × 2 · `CG_CheckModifyUCmd`, `CG_SetClientViewAngles`. The campaign prediction path can modify the outgoing command and restore view angles on camera handoff.
- new `weapon.pickup-touch` · JK2SP × 1, JK3SP × 1 · `CG_TouchItem`. Gate client-side pickup through distance and item eligibility before reporting the predicted event.
- new `network.campaign-snapshots` · JK2SP × 6, JK3SP × 6 · `CG_ReadNextSnapshot`, `CG_SetEntityNextState`, `CG_SetNextSnap`. CG_ProcessSnapshots consumes campaign frame states and resets interpolation on restart. This is separate from MP command replay.
- new `combat.campaign-suicide` · JK2SP × 1, JK3SP × 1 · `Cmd_Kill_f`. ClientCommand allows the campaign player to trigger the suicide path.
- new `saber.drop-command` · JK3SP × 1 · `Cmd_SaberDrop_f`. Player command drops one or both equipped Academy sabers.
- new `weapon.bacta` · JK2SP × 1, JK3SP × 1 · `Cmd_UseBacta_f`. Campaign item use checks and consumes the carried healing item.
- new `weapon.campaign-binoculars` · JK2SP × 1, JK3SP × 1 · `Cmd_UseElectrobinoculars_f`. Enter or leave the active electrobinocular view from player input.
- supporting `presentation.goggles` · JK2SP × 1, JK3SP × 1 · `Cmd_UseGoggles_f`. Toggle light amplification from the selected inventory item.
- supporting `presentation.inventory-command` · JK2SP × 1, JK3SP × 1 · `Cmd_UseInventory_f`. Route the selected inventory item to its equipment-specific command.
- new `weapon.outcast-seeker` · JK2SP × 1 · `Cmd_UseSeeker_f`. Choose a viable spawn point before deploying the personal seeker.
- new `weapon.campaign-sentry` · JK2SP × 1, JK3SP × 1 · `Cmd_UseSentry_f`. Admit the campaign sentry request before creating the deployable NPC.
- excluded · JK2SP × 2, JK3SP × 2 · `Cmd_ViewObjective_f`, `Cmd_Where_f`. Developer objective and position queries only. They do not change objective completion or movement.
- new `player.campaign-taunt` · JK2SP × 2, JK3SP × 3 · `G_Taunt`, `G_TauntSound`, `G_Victory`. ClientCommand initiates a campaign taunt or victory cue independently of multiplayer gesture events.
- supporting `mission.remote-view` · JK2SP × 4, JK3SP × 3 · `G_GetSelfForPlayerCmd`, `Svcmd_Control_f`, `Svcmd_ExitView_f`, `Svcmd_FollowProbe_f`. Resolve the controlled actor and initiate or release a remote view for player commands.
- new `player.drag-target` · JK3SP × 3 · `G_GrabEntity`, `G_ReleaseEntity`, `Svcmd_Grab_f`. Establish or clear the selected held actor. The campaign drag update can also release its target.
- supporting `player.academy-appearance` · JK3SP × 2 · `Svcmd_PlayerModel_f`, `Svcmd_PlayerTint_f`. Apply model or tint settings through the Academy console interface.
- new `saber.configuration-command` · JK2SP × 1, JK3SP × 3 · `Svcmd_SaberBlade_f`, `Svcmd_SaberColor_f`, `Svcmd_Saber_f`. Change the selected hilt, blade activation or color from a campaign console command.
- excluded · JK2SP × 9, JK3SP × 12 · `Svcmd_Difficulty_f`, `Svcmd_Knockdown_f`, `Svcmd_SetSaberAll_f`. Administrative diagnostics, skill, scripted test and cheat commands bypass ordinary mission progression and earned abilities.
- unresolved · JK3MP × 1 · `StandardSetBodyAnim`. StandardSetBodyAnim has a body animation implementation in g_cmds but no proven command-table entry or direct caller.
- new `systems.server-commands` · JK2MP × 2, JK2SP × 3, JK3MP × 3, JK3SP × 2 · `ClientForString`, `ConsoleCommand`, `svcmdcmp`. ConsoleCommand handles server-side command dispatch and server client lookup separately from player movement and user commands.

## Retail-first scope review

### Scope network-address-filter

**Apply server IP admission filters** · `network.address-filter`

Native connection handling needs a separate comparison for persisted masks and filter direction.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · AddIP - Parse address filters and update the server ban list before admitting packets. `game/g_svcmds.c:AddIP`, `game/g_svcmds.c:G_FilterPacket`, `game/g_svcmds.c:G_ProcessIPBans`, `game/g_svcmds.c:StringToFilter`, `game/g_svcmds.c:Svcmd_AddIP_f`, `game/g_svcmds.c:Svcmd_RemoveIP_f`, `game/g_svcmds.c:UpdateIPBans`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · AddIP - Parse address filters and update the server ban list before admitting packets. `game/g_svcmds.c:AddIP`, `game/g_svcmds.c:G_FilterPacket`, `game/g_svcmds.c:G_ProcessIPBans`, `game/g_svcmds.c:StringToFilter`, `game/g_svcmds.c:Svcmd_AddIP_f`, `game/g_svcmds.c:Svcmd_ListIP_f`, `game/g_svcmds.c:Svcmd_RemoveIP_f`, `game/g_svcmds.c:UpdateIPBans`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope network-campaign-snapshots

**Reset campaign snapshot interpolation** · `network.campaign-snapshots`

SP presentation resets local entity histories without replaying multiplayer input.

- **JK2SP** · applies · CG_ReadNextSnapshot - CG_ProcessSnapshots consumes campaign frame states and resets interpolation on restart. `cgame/cg_snapshot.cpp:CG_ReadNextSnapshot`, `cgame/cg_snapshot.cpp:CG_ResetEntity`, `cgame/cg_snapshot.cpp:CG_RestartLevel`, `cgame/cg_snapshot.cpp:CG_SetEntityNextState`, `cgame/cg_snapshot.cpp:CG_SetInitialSnapshot`, `cgame/cg_snapshot.cpp:CG_SetNextSnap`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · CG_ReadNextSnapshot - CG_ProcessSnapshots consumes campaign frame states and resets interpolation on restart. `cgame/cg_snapshot.cpp:CG_ReadNextSnapshot`, `cgame/cg_snapshot.cpp:CG_ResetEntity`, `cgame/cg_snapshot.cpp:CG_RestartLevel`, `cgame/cg_snapshot.cpp:CG_SetEntityNextState`, `cgame/cg_snapshot.cpp:CG_SetInitialSnapshot`, `cgame/cg_snapshot.cpp:CG_SetNextSnap`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope network-client-admission

**Admit a connecting multiplayer client** · `network.client-admission`

Native client lifecycle precedes SpawnToPoint. Password and address restrictions need distinct comparison.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · ClientConnect - Validate a new client or bot before allocating play state, including Academy address comparison. `game/g_client.c:ClientConnect`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · ClientConnect - Validate a new client or bot before allocating play state, including Academy address comparison. `game/g_client.c:ClientConnect`, `game/g_client.c:CompareIPs`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope network-scaled-health

**Compress entity health for display** · `network.scaled-health`

SiegeBrush replication is one consumer. A display scale cannot be inferred from damage calculation.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · excluded · ClientUserinfoChanged and ClientSpawn use maxHealth for players. They do not compress entity health into a scaled display field.
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · G_ScaleNetHealth updates entity display health from damage and spawn paths. `game/g_utils.c:G_ScaleNetHealth`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope network-scoreboard-rows

**Encode scoreboard rows for clients** · `network.scoreboard-rows`

Classic HUD consumes scores. The server chooses wire rows and visible fields before drawing.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · DeathmatchScoreboardMessage - Encode the scoreboard rows for clients requesting current standings. `game/g_cmds.c:DeathmatchScoreboardMessage`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · DeathmatchScoreboardMessage - Encode the scoreboard rows for clients requesting current standings. `game/g_cmds.c:DeathmatchScoreboardMessage`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope network-skeletal-trace

**Refine client traces against posed bodies** · `network.skeletal-trace`

Q4 native traces need separate scrutiny for model refinement in targeting and camera obstruction.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · excluded · CG_Trace clips against collision models and snapshots. No client Ghoul2 mesh refinement follows the coarse hit.
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · CG_G2Trace - Ghoul2 refinement in crosshair scans and third-person occlusion checks supplements the client collision trace. `cgame/cg_predict.c:CG_G2Trace`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope network-team-command

**Send a server command to one team** · `network.team-command`

Native team chat is only one possible consumer. This filter applies to arbitrary team commands.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · G_TeamCommand - Team filter selects the recipients of a server command before transport. `game/g_utils.c:G_TeamCommand`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · G_TeamCommand - Team filter selects the recipients of a server command before transport. `game/g_utils.c:G_TeamCommand`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope network-userinfo

**Validate multiplayer names and userinfo** · `network.userinfo`

PlayerDefinition chooses a player class after admission. Name cleanup and configurable validation precede publication.

- **JK2SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK2MP** · applies · ClientCleanName processes network names, independent of the later OpenJK validation mask. `game/g_client.c:ClientCleanName`
- **JK3SP** · excluded · campaign players use a local state lifecycle outside server client admission and replication.
- **JK3MP** · applies · ClientCleanName and configurable OpenJK G_ValidateUserinfo run before publication. `game/g_client.c:ClientCleanName`, `game/g_client.c:G_ValidateUserinfo`, `game/g_client.c:Svcmd_ToggleUserinfoValidation_f`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation network-address-filter

[Apply server IP admission filters](#scope-network-address-filter)

- **JK2MP, JK3MP** · partial · `network.address-filter.mp.owner1` · `src/game/Game_network.cpp:idGameLocal::ModerationRefuseBanned`. ServerAllowClient consults ModerationRefuseBanned for connection addresses. Native address prefixes differ from wildcard IP masks and reverse filtering.

### Implementation network-campaign-snapshots

[Reset campaign snapshot interpolation](#scope-network-campaign-snapshots)

- **JK3SP** · partial. `network.campaign-snapshots.sp.boundary`. CG_RestartLevel clears client entities and reacquires the initial snapshot. Q4 ExecuteMapChange instead unloads the world, calls MapShutdown and MapClear, then initializes the next map. RunGameTic drives the local simulation directly. This resets prior entities, but does not implement retail per-snapshot interpolation or teleport flags.
- **JK2SP** · partial. `network.campaign-snapshots.sp.boundary`. CG_RestartLevel clears client entities and reacquires the initial snapshot. Q4 ExecuteMapChange instead unloads the world, calls MapShutdown and MapClear, then initializes the next map. RunGameTic drives the local simulation directly. This resets prior entities, but does not implement retail per-snapshot interpolation or teleport flags.

### Implementation network-client-admission

[Admit a connecting multiplayer client](#scope-network-client-admission)

- **JK2MP, JK3MP** · partial · `network.client-admission.mp.owner1` · `src/game/Game_network.cpp:idGameLocal::ServerAllowClient`. ServerAllowClient checks capacity, reserved slots and passwords before player creation. Raven duplicate address and userinfo rules remain separate.

### Implementation network-scaled-health

[Compress entity health for display](#scope-network-scaled-health)

- **JK3MP** · partial · `network.scaled-health.mp.owner1` · `src/game/jkx/mp/SiegeBrush.cpp:jkxSiegeBrush::WriteToSnapshot`. SiegeBrush transmits nonnegative health in 16 bits and ReadFromSnapshot restores the absolute value. This replaces scaling for breakables only, without the retail normalized max/current pair.

### Implementation network-scoreboard-rows

[Encode scoreboard rows for clients](#scope-network-scoreboard-rows)

- **JK2MP, JK3MP** · partial · `network.scoreboard-rows.mp.owner1` · `src/game/MultiplayerGame.cpp:idMultiplayerGame::WriteToSnapshot`. Match snapshots carry scores into native client state. Classic match rows consume the replicated data, with Raven field packing and awards still to compare.

### Implementation network-skeletal-trace

[Refine client traces against posed bodies](#scope-network-skeletal-trace)

- **JK3MP** · partial · `network.skeletal-trace.mp.owner1` · `src/game/jkx/gamesys/Crosshair.inl:idPlayer::DrawReticle`. DrawReticle uses MASK_SHOT_RENDERMODEL for an unmounted 4096-unit trace and resolves the hit actor. This covers crosshair refinement only, not every CG_G2Trace camera and event consumer.

### Implementation network-team-command

[Send a server command to one team](#scope-network-team-command)

- **JK2MP, JK3MP** · missing. Retail target_print sends team-filtered center prints through G_TeamCommand. No corresponding converted target_print or team center-print path exists. ProcessChatMessage filters chat alone.

### Implementation network-userinfo

[Validate multiplayer names and userinfo](#scope-network-userinfo)

- **JK2MP, JK3MP** · partial · `network.userinfo.mp.owner1` · `src/game/Game_local.cpp:idGameLocal::SetUserInfo`. Native game userinfo installation feeds player UserInfoChanged before presentation. Raven name stripping and configurable validation rules need separate review.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review network-command-replay

- **JK3MP** · Predict trigger interaction · partial; Reconcile speculative recoil · partial · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::ClientPredictionThink` · `network.command-replay.mp.1`. LocalClientPredictionThink tests active item and spectator multi-trigger touches without general teleport and push prediction. ReplayBladeContact and ReplaySaberWounds rebuild speculative Academy contact delays. Full recoil correction remains unverified. [Prior evidence](#academy-ffa-loopback)

### Review network-password-advertisement

- **JK2MP, JK3MP** · Publish password requirements after server settings change · partial · `src/game/Game_network.cpp:idGameLocal::ServerAllowClient` · `network.password-advertisement.mp.review1`. ServerAllowClient uses the advertised si_usePass switch and warns on empty credentials. It does not derive that bit from the retail empty or none sentinel. [Prior evidence](#scope-network-password-advertisement)

### Review network-siege-teammate-stats

- **JK3MP** · Send visible teammate stats to eligible Siege classes · missing. Siege class selection and ordinary client snapshots do not send a periodic visible-teammate report to eligible classes. [Prior evidence](#scope-network-siege-teammate-stats)

### Review network-special-broadcast

- **JK2MP, JK3MP** · Expand snapshot recipients for the Master and Force Sight · missing. Native snapshot visibility lacks the per-observer Jedi Master and Sight recipient update after client commands. SP Sight rendering cannot extend MP delivery. [Prior evidence](#scope-network-special-broadcast)

### Review network-stale-commands

- **JK2MP, JK3MP** · Move a client with stale command timestamps to spectators · partial · `src/game/Player.cpp:idPlayer::CheckInactivity` · `network.stale-commands.mp.review1`. CheckInactivity can move humans to spectators or drop them. It times unchanged input rather than command age and exempts bots and frozen play. [Prior evidence](#scope-network-stale-commands)

### W8 Academy snapshot distance

Academy MP adds a [world distance decision](jkx-world-source-inventory.md#w8-academy-distance-cull) after portal visibility. Each remote view measures its own entity distances. The followed player supplies the ordinary eye. Q4 keeps its player exemptions, arena isolation, demo behavior, stale transitions and resend mask. The sender still writes the same PVS bits and entity payloads. Sky effects qualify before first activation, including on the listen client. Outcast retains its existing PVS path.

The policy fixture passed for equality, fractional distance, the full diagonal and disabled culling. W9 should place a remote client across the cutoff, re-enter before acknowledging the previous snapshot, and check a visible portal into a distant room. Check spectating and repeat on Outcast. Raven random terrain uses its own 5,000-unit branch, deferred with the random-map producer.

### W8 permanent sound sets

Both MP variants retain global speakers through the snapshot visibility gate. Academy static sets use the map PVS bit within their instance and omit the state payload. ClientReadSnapshot already admits visible map entities without a baseline. No bit widths or entity event layouts changed. See [speaker visibility and pending network checks](jkx-world-source-inventory.md#w8-speaker-visibility-and-repeats).

### W8 transient transfer feedback

Both arenas use the Q4 unreliable world event path for teleport and spawn feedback. The 18-byte payload carries instance, direction, optional source spawn ID and three position floats. The six-byte envelope identifies the world and event. SendUnreliableMessagePVS filters against the actor instance and the event position. The local listen view runs separately. Clients reject delayed events from other instances. A lost event can omit feedback without changing movement or replay. See [the W9 delivery checks](jkx-world-source-inventory.md#w8-arena-teleport-events).

### W8 Siege reserve pairs

For network.snapshot.mp.1, the original and OpenJK Academy ClientSpawn double eligible pools. JKX keeps Q4 command replay and nine-bit field order. Siege encodes a large pool of 511 to 600 as its excess over 511 and adds 256 to the paired small pool. A small pool of −1 becomes 255 in that case. The decoder recognizes only that reserved range. Ordinary counts and the original unlimited codes retain their meanings. Both ends need this implementation for over-capacity Siege reserves. Other modes keep their previous encoding.

CheckSiegeAmmo round-tripped all 31,304 legal input pairs, including −1 on either side. The Release policy executable passed. This covers the codec. W9 must check both snapshot paths against rejected and accepted commands, a charge crossing 511 and respawn under latency. The existing life correction and remote limb consumers are unchanged.

### W8 Siege weapon grants

The later Siege weapon grant also carries EF_DOUBLE_AMMO in the high bit of the detpack field. Accepted snapshots restore it before replay. Check the first shot after respawn and after a rejected command with a 600-round reserve. See [class fixture results](jkx-world-source-inventory.md#w8-siege-starting-weapons).

### W8 Outcast fragment baseline

ServerWriteInitialReliableMessages now uses an appended JK2MP event with an exact 5 or 123 byte payload. ClientReceiveEvent validates the flight before accepting the life and defers presentation until the matching death. The live payload, snapshot layout and Academy path are unchanged. See [scope and outstanding checks](jkx-world-source-inventory.md#w8-outcast-fragment-baseline).

### W8 Outcast fragment visibility

This supersedes the five-byte fresh-join fallback. JK2MP now requires the full 123 bytes on initial delivery. InstanceClear discards pending cut events before map entity repopulation. Arena joins and repopulation target the affected viewer only. See [retail gates and qualification](jkx-world-source-inventory.md#w8-outcast-fragment-visibility).

### A4 direct-fire integration

Remote Bryar charge presentation reads the existing charge timestamp without advancing the observer firing thread. The numbered projectile carries the released charge. Check a cancelled hold, a weapon switch and a new life. No new snapshot fields. See [A4 weapon evidence](jkx-weapon-source-inventory.md#a4-direct-fire-and-penetration). Live verification remains scheduled for A9.

### F3 reflected missile speed

[Force throws](jkx-force-source-inventory.md#f3-object-and-arena-throws) keep the existing projectile snapshot layout. A new reliable world event carries the spawn ID, launch time and speed of a boosted shot. Clients retain the correction across PVS entry, reject future legs and ignore reused slots. Initial state and instance transfers replay active corrections. Verify both event orderings and reconnect in F9 with matching client and server builds.

### F5 Drain transitions

Both MP variants retain the existing player snapshot layout for reserve and health. A new reliable entity event carries 19 bytes for life, arena, cast and hand deadlines, cooldown, paid visual pass and renewability. Native event time orders the transitions. The server publishes changes and sends a baseline on connection and instance transfer. Only Outcast also restores severed limbs. A missing accepted start clears a predicted cast on correction.

[RestoreDrainMP](../../src/game/jkx/mp/DrainNetwork.inl "jkxMultiplayerPlayer::RestoreDrainMP") selects the last eligible sample before replay. Newer samples stay queued. An expired finite channel, different arena, new life or death cannot revive the old cast. F5NetworkTest passed the deterministic checks. F9 still needs peer and spectator observations under loss and during re-entry. Use matching game modules for the added event.
### F6 enhancement replay

Both arenas retain their existing player snapshot. Academy Sight remains in that payload. A 46-byte reliable instance event carries life, instance, eight enhancement clocks, Outcast Sight and the independent rifle dodge clip and deadline. Initial state and pause shifts use the same fields. Apply samples no newer than the restored snapshot before replay. Reject another life, instance or invalid pose. Confirm remote activation, expiry and instance changes at F9.

### F7 team recipients

The arena server builds one 32-bit mask from accepted slots, covering the Q4 client limit. The transient unreliable event sends the type and mask in the caster PVS. The listen server handles its own visible copy. Receipt plays feedback only, without modifying resources. Check multiple simultaneous beneficiaries and loss in [F9](jkx-force-source-inventory.md#f7-telepathy-and-team-powers).

### F8 arena gestures

The 46-byte enhancement event still carries Seeing for Outcast. Academy uses the same slot for the push deadline because its snapshot already carries Seeing. Academy reserves bit 3 of the dodge byte for the get-up Push torso. Use matching builds. The event length and player snapshot layouts are unchanged. Recheck life and instance rejection, late joins and reordered delivery in F9. See [F8](jkx-force-source-inventory.md#f8-presentation).

### F9 Force rewind

Game_network restores the acknowledged frame before incrementing into replay. Keep the outgoing press latch by frame, life and instance. Reconcile the predicted hand separately from the reliable impulse sequence. No snapshot fields changed. See [F9](jkx-force-source-inventory.md#f9-persistence-and-defense).

### A2 selected equipment and A5 guidance

Matching builds use the existing reliable impulse channel for release (73) and selected tags (74-84). The local use key never widens the transmitted command. A private failure event carries the player's life and reason. Academy reserves bit 5 of the existing enhancement pose byte for Pull, leaving the snapshot deadline, payload size and Outcast layout intact. Check a stale-life failure after respawn and a rejected press during replay.

### Private duel boundaries

An appended reliable event sends a one-byte intent and publishes eleven bytes of server state per actor, including on initial join. Only the server traces the target and checks player lifetime. No snapshot fields changed. Initial join during a duel still needs live verification. See [pair authority](jkx-modes-source-inventory.md#private-duel-authority).

### N18 Academy actor snapshots

The server keeps the Q4 snapshot layout. Acknowledging a new visible actor checks the slot generation and arena instance before replaying an already detached astromech head to that peer. The receiving actor invalidates cached channels on pose reset, unlinks stale combat geometry and reveals a dead replica without restoring its live collision. See [N18](jkx-npc-source-inventory.md#n18-actor-integration). Check late join, slot reuse, hidden death, removal and PVS return under Vulkan. Repeater and demo behavior and the per-spawn nonsolid bit remain unverified. These checks do not qualify player interpolation.

## S9 Preview teardown

[MapShutdown](../../src/game/Game_local.cpp "idGameLocal::MapShutdown") releases the [Academy saber preview](jkx-saber-source-inventory.md#s9-independent-academy-saber-preview) beside the campaign portrait. The world and animators are private render resources, absent from saves and snapshots. Clearing an unallocated scene is safe in either title and mode. Release 36DADB936489 exercised the SP preview and Outcast shutdown. Arena teardown remains source-reviewed.

## R0 admission

The two SP campaigns exclude remote admission. Their local userinfo, campaign snapshots and shutdown paths retain their existing owners. JK2MP and JK3MP use the same verified Q4 connection and dictionary transport. No fields were added to connect packets, snapshots or saves.

* **Address filtering.** Raven 85f5846 and d71d53e8 call G_FilterPacket from ClientConnect. Both use a zero or omitted octet as a wildcard. JKX keeps this convention for addip, removeip and listip, including duplicate entries and inverted g_filterBan. It rejects malformed octets and warns at the archive boundary instead of saving a partial mask. These IPv4 rules supplement native moderation, which still owns CIDR and IPv6 bans. The later OpenJK literal-zero and star syntax is outside the release mapping.
* **Connection policy.** [ServerAllowClient](../../src/game/Game_network.cpp "idGameLocal::ServerAllowClient") checks credentials before reserving a private slot. JK2 checks enabled passwords exactly. The Academy release had disabled this gate. JKX retains the OpenJK correction and its first-connect address limit (b319c52f). Existing connections must exceed g_maxConnPerIP before denial, so the default permits four. The server counts verified addresses, ignores ports for comparisons and exempts a returning endpoint. Q4 separately applies its subscriber limit and manages challenge, pure checks, capacity, bots and slot recycling. A reconnect with the same client ID but a changed port can count against the Academy limit until the old connection leaves. Only the async server sees both client IDs.
* **Password changes.** [UpdatePasswordMP](../../src/game/jkx/mp/Password.inl "UpdatePasswordMP") runs at server registration and frame updates. Empty and case-insensitive none disable the password. Academy replaces percent with period to match packet decoding. Outcast retains the configured value. Case-only edits count. Only g_needpass and si_usePass are published and map shutdown restores the native switch.
* **Identity.** Q4 sends reliable userinfo separately from admission. [SetUserInfo](../../src/game/Game_local.cpp "idGameLocal::SetUserInfo") validates before EnterGame and rebroadcast. Both titles retain native UTF-8, numeric, reserved, mute and duplicate protections alongside Raven space, color and byte constraints. Outcast substitutes badinfo on invalid first input. Academy rejects invalid first remote submissions and the transport stops publication after disconnect. Subsequent malformed edits preserve the accepted identity. Local and retained records are rechecked at title resolution. Bots can supply a name alone. Academy exposes the OpenJK validation mask (36fda213 onward) for mapped keys and text. Native dictionaries, channel rate, framing and local prediction replace the corresponding Q3 string checks. Size uses mapped fields only.

Release compilation and the native combat policy fixture passed for mask parsing, duplicate removal, password sentinels, percent handling, exact address matching, count boundaries, name cleanup and malformed text. These are source and fixture results only. R5 live checks on FFA Raven and FFA2 must exercise admission, rejected initial and changed identities, browser lock updates, reconnect at the address limit, bots and title transitions. The native slot can precede the first dictionary. If pre-slot identity is required, the async connection protocol owns that dependency. Check packet order before changing the wire contract.

## R1 snapshot ownership

### Campaign discontinuities

Both Raven SP releases and OpenJK use CG_ReadNextSnapshot, CG_SetInitialSnapshot, CG_SetEntityNextState and CG_SetNextSnap to establish adjacent samples. CG_ResetEntity and CG_RestartLevel prevent interpolation across a teleport or reversed clock. Outcast reinitializes client entities and Academy clears them. Q4 runs local SP directly. ExecuteMapChange, MapShutdown, MapClear, fresh pose sampling and transient view reset on restore replace the client snapshot queue. See f752f6fee, cf941f179 and 6554620f9.

Small displacements can pass Q4's ordinary interpolation limits. The SP [history reset](../../src/game/jkx/sp/Snapshot.inl "ResetActorHistorySP") now returns an interpolated actor and its bound visuals to their authoritative poses, then clears the player's view samples. It runs on same-actor spawn, teleport, scripted actor origin assignment and a successful aerial crouch hull shift. A blocked stand, ordinary movement and both MP modes retain their samples. The Academy vehicle angle toggle is commented out in retail. Actorless loose-object teleports have no current JKX trigger producer. The world owner should check missile and item cuts if that scope is added.

### Multiplayer reconstruction

Both MP variants use Q4 player deltas and the JKX extension in [ReadFromSnapshot](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReadFromSnapshot"). CG_EntityStateToPlayerState is not the active Academy prediction loop. The current life, saber configuration, lock and style state and Force ranks come from the server before replay. Character appearance follows validated userinfo and SetupGameModelMP. The native player definition selector supplies player_academy_mp on initial spawn and reserve reset. Only explicit prediction arenas override the starting kit. JK2MP retains its snapshot fields and command acknowledgements.

Academy ClientSpawn in d71d53e8 and OpenJK 260c59c2 retains the accepted Siege index. Previously 6e2435d26 inferred neutrality from the team and 4055ed2ab left the class stance on the server. The server and replica now install the same team and one-based class from the map declaration. The [reserve codec](../../src/game/jkx/jk3mp/SnapshotOwner.h "PackSiegeReservesJK3MP") preserves five nine-bit fields. Bits six and seven of each small pool carry the six-bit selection. The low six bits distinguish ordinary counts through 50 from unlimited. The carry and double-ammo flags keep bit eight. Zero clears the class. Installation precedes the ammunition acknowledgement check and never regrants equipment. Character and event-specific timing remain separate R2 and R3 checks.

Academy requires matching snapshot revision 1. The existing connect capability word advertises the revision in bits 16–23. The server checks before admission and again on retained connections after map changes. The client checks full serverinfo during map load before player snapshots. Q4 protocol numbering and packet lengths stay unchanged. Legacy Outcast servers and clients have no revision requirement.

### Health display

Academy G_ScaleNetHealth in both references sends nonnegative values below 1000 maximum health. From 1000 upwards it divides both by 100 and keeps live targets at one or higher. JKX retains absolute gameplay health and [scales the displayed pair](../../src/game/jkx/jk3mp/NetHealth.h "ScaleNetHealthJK3MP") at the Classic crosshair. Brush and turret health follow showhealth. Emplacements and E-Web use their own maxima. The converter keeps teamowner for turret colors. A remote NPC lacking a known maximum has no bar. The NPC replica owner must supply the authored maximum and showhealth for late arrivals. Siege item and mounted NPC owners must expose corresponding values when their runtime entities are available. Check first visibility after damage rather than inferring a maximum from current health.

R5 live checks remain pending. Observe a short scripted move, an airborne tuck and save restoration on Kejim Post and Yavin1b. Exercise peer rejection and rotation on FFA Raven and FFA2. For Siege, queue another class during a predicted pickup, then compare the current owner, spectator and reinforcement spawn and check damaged objectives at late join.

### R1 fixture evidence

Release bc64ae027 linked game module C852E79B0D95 and passed the native combat policy fixture. It checks all four history dispatches, unsupported inputs, health boundaries and 1,033,032 class and reserve combinations including unlimited ammo and paired carries. The connection budget fixture passed with 124 server-info variables and all eight negative controls. Matching and mismatched revision checks use the existing capability word. These are deterministic checks, not live joins or captures.

## R2 command replay

All four register rows apply to JK2MP and JK3MP. The two SP variants have no remote command stream, predicted trigger pass or MP event reconciliation. Their weapon and collision execution stays separate. Compared the Outcast release at 85f5846 and Academy at d71d53e8 with OpenJK and the current Q4 player loop.

- **network.stale-commands**. Both G_CheckClientTimeouts implementations test the elapsed command age strictly after the configured seconds. The Q4 inactivity rule inherited in 22159d559 tests changes in input. [CheckInactivity](../../src/game/Player.cpp "idPlayer::CheckInactivity") now tests consecutive duplicate ticks independently because DuplicateUsercmd advances the timestamp. Q4 retains spectator admission, bot and campaign exemptions and its own idle moderation.
- **network.command-replay**. Both CG_PredictPlayerState paths replay after acknowledgement. [PredictTriggerTouchesMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PredictTriggerTouchesMP") uses the pad velocity from 28e9004ee and restores the missing client brush from the 29b88404a teleporter path. Free spectators can predict an ordinary teleport. A followed player cannot initiate touches. The grey hyperspace frame accumulates across replay while the server selects the destination. Check dynamically activated brushes and first-person weapon visibility in R5.
- **Correction and recoil**. Extend 4a15a0b33, fb587ebb5 and 6c0652488 by discarding traces for a denied press before stopping the cut. Replay all local samples in tick order against one remote primary blade sample. Additional remote hilts need R3 pose evidence. Outcast lacks Academy's first-person kick producer. Academy follows release CG_FireWeapon and CG_OffsetFirstPersonView for both modes of rocket and concussion, with 200 ms rise and 600 ms return. OpenJK changed primary and rocket feedback to shake. Retain the native feedback scale. Replay the outstanding secondary push from 99bf96141 without invoking weapon fire again.
- **network.command-rng**. Both PM_irand_timesync implementations advance Q_random before taking the low sixteen bits. [BeginMove](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::BeginMove") resets the cursor even on a repeated command. Kata checks consume draws before Outcast's neutral cut. Bounces continue the sequence. Academy uses the accepted saber attack for broken-arm pain, with only the server sending the cue. Saber lock exertion needs a lock-event producer and a fixed-seed release trace. Mounted Academy torso choices need a vehicle command producer and a rider replay check.
- **network.command-events**. Keep the existing Q4 entity event transport for both PM_AddEvent forms. [CrashLandEventMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CrashLandEventMP") computes the roll, water and Force-adjusted severity once. Local view deflection is an assignment at the simulated tick. Server audio and damage remain single-shot. DoFall uses separate thresholds for corpses, Academy knockdowns and ordinary landings. Q4's second landing path no longer runs for either arena player. No change to snapshot fields or event ordinals.

R5 must compare owner, observer and authority through duplicate commands, a forced denial, repeated guard contacts, landing and roll, a pad and a teleporter on FFA Raven and FFA2. Check both a held direction and transport silence with a shortened timeout. Regenerate Outcast movement audio before checking the two impact samples. Check Siege class restoration alongside correction and verify campaign concussion behavior independently.

### R2 fixture evidence

Release 15582a533 linked game module 39A634302C85, client and dedicated server. The native combat policy suite passed the timeout boundary, trigger filtering, spectator contact, replayed and rejected recoil, saber recovery and landing thresholds. The extended command test compares two executions of 99 draws for each of 65,536 low words against the fractional Q_random result, plus chained opener, bounce reroll and broken-arm cases. Fresh LLVM 23.1.7 resolver diagnostics reported no errors in the affected translation units. These checks do not establish live network or audio behavior.

## R3 remote actors

The two SP variants have local actors and no followed-client snapshot stream. Their existing Sight selection, objects, scripted hints and colors stay campaign-owned. The two MP variants use Q4 snapshot history, relayed commands and native collision. No save or network fields changed.

### Pose and contact

Both 85f5846 and d71d53e8 CG_InterpolatePlayerState, and OpenJK 260c59c2, interpolate follow and demo samples across an interval, using a short angle arc and wrapped bob cycle. Q4 has no future snapshot. [PrepareRemotePoseMP](../../src/game/Player.cpp "idPlayer::PrepareRemotePoseMP") uses the last received pair for the displayed origin, velocity, angles and bob. Local control and ordinary remote movement keep Q4 prediction. The follow view skips predicted touches. Handoff, stale removal, life or instance changes, explicit teleport, server yaw reset and large corrections cut the interpolation. A short same-yaw transfer cannot be identified exactly from the current world pulse and position delta. The transport owner must supply an actor discontinuity marker before testing that case independently of ordinary walking.

R2's replay followed the primary socket from fb587ebb5 and 6c0652488. [SampleReplayBladesMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SampleReplayBladesMP") now follows the active indexed emitters with the same model-space hand, wrist and blade offsets as the rendered equipment. Retain the source blade index when testing guard dimensions. A missing previous emitter cannot supply a swept triangle. Select the nearest intercept per local ray before applying one rebound. Server contact and damage remain authoritative.

### Recipients and visibility

The release G_UpdateForceSightBroadcasts implementations stop at the first other active Sight user in sorted order within 1,500 units, even if the subsequent pitch or yaw test fails. [SightBroadcastMP](../../src/game/Game_network.cpp "SightBroadcastMP") uses both inclusive 50-degree axes and the actual receiving client, preserving native PVS, instance and team rules. Equal scores retain slot order. Academy prioritizes the lone Power Duel contender. OpenJK codemp instead scans all observers and changes the distance constants. The Academy release calls a disabled Master helper. Outcast's active 2,500-unit Master rule remains blocked on the game-mode owner supplying GT_JEDIMASTER and carrier identity. Once available, verify multiple observers in the cone before and after transfer.

Sight uses the existing enhancement deadline for Outcast and snapshot state for Academy. [PresentSightMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PresentSightMP") follows the viewed player's rank and colors. It reuses the native campaign projection from bafc1583d, with separate client filtering and per-view depth. Check ordinary visibility at rank one, the through-wall shell at ranks two and three, a closed portal, a changed follow target, stale data and reconnect. Verify FFA yellow, team colors and Siege ally/enemy colors. This is the Q4 additive projection, with no separate Raven minimum-light rendering flag.

### Academy posed traces

Only JK3MP calls CG_G2Trace for precise dynamic reticles. [DrawReticle](../../src/game/jkx/gamesys/Crosshair.inl "idPlayer::DrawReticle") selects a native posed or bounding-box ray, with the Academy distance cull for dynamic traces. Use the actual E-Web muzzle or emplaced origin and pitch when seated. Both SP and Outcast MP retain their previous rays. The Academy missile mark producer is compiled out and the radius producer leaves roastPeople false in both d71d53e8 and OpenJK. Do not generate marks from those inactive branches. MP vehicles must supply a rider and camera profile at V10 before testing cameraAlpha and fighter retargeting. The FX test has a separate collision contract.

Academy FxTemplate enables expensive physics for ghoul2Collision and FxPrimitives then requests G2Trace. Of 376 effective EFX files in assets0–3, only effects/mp/test_sparks.efx declares that flag. OpenJK cg_main registers it as a test effect. Native rvParticle::RunPhysics passes point or volume movement through idGameLocal::Translation with solid and render-model contents. Q3RunnerGraph imports debris usePhysics but does not bind that separate skeletal flag. Keep the FX test out of gameplay coverage. The converter and BSE owners should compare a limb-edge spark against the actor hull if that flag is used by a playable effect.

R5 live checks include both FFA maps with owner, observer and late joiner. Compare local, follow and free-camera poses during a correction, verify remote single, staff and offhand contacts and compare Academy dynamic, imprecise and static targeting at a limb edge. Include the campaign Sight check on Yavin1b.

### R3 fixture evidence

Release game module for 5cdd68e95, SHA-256 1F6E8656B60627AF78C29DFB65BF52E9B23D1C71020E1020D9C29A43556FD86E under builddir/content/jkx. The incremental build and openq4-jk2-combat-policy-test passed. RemotePoseTest, BroadcastTest and PosedTraceTest exercise interpolation and cuts, receiver ordering and sight bounds, and posed targeting policy. Fresh clangd diagnostics reported no errors in the eight reviewed translation units. These checks cover decisions in isolation. R5 owns the staged Vulkan owner, observer and late-join comparisons above.

## R4 match data

Neither campaign has a competitive score request, team command or Siege recipient list. Their player updates and local mission notices remain independent. Multiplayer match data uses the native client roster, game instance and reliable channel. No campaign save or existing snapshot field changes.

### Requested standings

Both Raven releases (85f5846 and d71d53e8) assemble fourteen fields per player in DeathmatchScoreboardMessage. CG_ParseScores retains the counters even though the scoreboard does not draw every award. OpenJK 260c59c2 keeps the Academy row shape. The existing snapshot owner supplies scores, wins and ping. [SendScoreStatsMP](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::SendScoreStatsMP") detects the score key opening on the server and requests packed counters for that client after the strict two-second delay. A listen host already owns the counters. Review uses the existing final statistics. Disconnect clears the request state.

[ClassicScoreRowsMP](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ClassicScoreRowsMP") rebuilds rows from current membership and rejects counter samples older than the connection. Connecting players report -1 and ping caps at 999. Multiple hits may exceed 100 percent accuracy. A tied leader does not earn perfect. In team games rank zero follows a red lead for everyone. Team skins and print recipients use Marine for red in both titles, correcting the older Outcast HUD assumption in f77fdd653. A carried flag follows the current CTF owner. Native scrolling and binary packets avoid Raven's text length and row limits. The diagnostic JKX_SCORE_ROW marks counter availability before the fourteen fields.

D2 owns score production. Compare the stun baton with Q4's gauntlet award, the strict three-second rapid kill with the native two-second window, and the impressive award with the railgun event. D7 must check assists, defense and captures at the flag. D5 must supply Outcast duel losses before a remote win/loss column can be shown there. None of those counters should be synthesized by the scoreboard.

### Team notices

G_TeamCommand addresses connected team members. The 86ca4c0f9 center-print path and 2d5dc7cc0 string table were already present when the older missing finding was reviewed. [UseTargetPrint](../../src/game/jkx/entity/TargetActions.inl "UseTargetPrint") now checks current admission and team within the target instance. An eliminated member can still belong to a team while a following spectator cannot. Both original releases allow a nonclient activator to fall through the private test. OpenJK suppresses that fallback. An Academy NPC has a client record but no network address, so a private print to one is discarded. Classic and Stock reuse the existing center-print transport and local display.

Across 45 Outcast and 57 Academy retail BSPs the audit found zero Outcast prints and 52 Academy prints using 46 translated Siege keys. Eight are team-specific, three red and five blue. Test both teams, private activation and an observer switching sides before the next trigger.

### Siege teammate reports

Academy G_RunFrame and G_SiegeClientExData require CFL_STATVIEWER, a strict one-second deadline and an origin PVS test. OpenJK reads level.gametype and keeps the recipient and display rules. [UpdateSiegeStatsJK3MP](../../src/game/jkx/jk3mp/SiegeStats.inl "jkxMultiplayerPlayer::UpdateSiegeStatsJK3MP") bypasses the normal snapshot teammate exemption. It sends a new, appended reliable message only to the selected viewer, with an explicit listen-host read and no repeater or server-demo playback. Existing message IDs retain their values. Use matching server and client builds.

Each entry carries health, maximum and reserve. The receiver associates ammunition with the weapon observed on receipt. Both ends are bound to spawn and life. A class change resets the cache and a different team, instance, weapon or stale sample suppresses the bars. The ten-second display limit follows CG_DrawSiegeInfo. Native bar widths clamp overhealth. See e0501c1fc for class ownership, bc64ae027 for targeting and 342f3c2f4 for conversion.

Reconvert older class declarations on both peers. To inspect without changing a mounted definition, run `jkxQ3Convert --title jk3 arena-def <BSP> <stem> <retail-base>` in an isolated profile. Compare `q3convert/jk3_<stem>.def` with the installed declaration. The native audit shares scene serialization, rejects conflicting output and leaves geometry untouched. Check Korriban's Dark Jedi Tech on the second side against a non-viewer, then change class, close a portal, switch weapon and reconnect. The old charge-light geometry alone lacks current class metadata.

### R4 fixture evidence

Release 2125baa13 built the client, dedicated server and game module. The linked module under builddir/content/jkx has SHA-256 `4AD6B0166ECBEAE2347E5AC044FB347B97F158155F03049AABA9505700F6ACBA`. Fresh LLVM 23.1.7 diagnostics returned no errors for nine translation units. The Outcast MP crosswalk indexed 3,385 definitions. The focused openq4-jk2-combat-policy-test passed with ScoreRowsTest, TeamPrintTest and SiegeStatsTest. The fixtures cover key edges, rank and flag policy, team membership, viewer eligibility, reserve validation, changed identity and expiry.

R5 still needs the staged Vulkan checks. Compare server and client JKX_SCORE_ROW samples through Tab, team changes and reconnect. Trigger notices with and without a team. Check the native audit output for the Dark Jedi Tech class flag before the Siege scenario. Korriban is absent from the installed map set and the old isolated map lacks the current notice entities. A metadata audit alone cannot qualify those triggers. Keep these cases separate from the deterministic results.

## R5 rider command routing

JK2SP and JK3SP keep local vehicle input and campaign restore. JK2MP has fixed guns. JK3MP also has independent mobile movement. Raven d71d53e8 cg_predict.c CG_Piloting and CG_PredictPlayerState (1344–1430, 1503–1525), g_active.c (3498–3507, 3580–3625) and OpenJK codemp cg_predict.c (1283–1297, 1438–1447) distinguish current pilots from passengers. A pilot advances matching vehicle command time with talk restrictions. A passenger follows the seat transform. Prediction repairs temporary player-state pointers after replay.

The JKX history at 68f092d5c and ad74be3ed and the controller callers show the missing boundary. Player input reaches SetInput, but the vehicle controller snapshot methods have no active caller for mobile JK3MP. The native position weapon index cannot identify a live pilot. jkxMount excludes MP. Both network.vehicle-replay outcomes remain missing. V0/V1 vehicle owners must expose seat role, pilot lifetime, vehicle trajectory and passenger geometry to the JK3MP snapshot owner. At V10 exchange seats, suppress controls during talk, drop an update, kill or eject the pilot and verify only the current rider steers after correction.

For fixed guns, ClientReadSnapshot collects spawn IDs while reading changed and baseline entities. It resolves users after install, including demo restore, before commands run. The same guard checks life, instance, health, stale state and spectator status. Local exit drops the link until the next authoritative correction. No new payload, predicted damage or client destruction.

### R5 qualification

Release DLL SHA-256 `D88ABCF638C68EB1E48F4CD22DEB5B9B30D5B33AEA35D39F3F7C7F91ADC517B8` matched builddir/content/jkx and .install/jkx. The native combat policy, saber sweep and Raven text fixtures passed. VehicleReplayTest covers the shared mounted ownership guard. The two arenas exercise general command correction, not an actual mounted exchange.

Run tools/tests/jkx_mp_prediction.py with --foundations jk2/ffa_raven or jk3/ffa2 and --x 3840 on this host. Repeat with --latency 100 --jitter 10 --drop 1. Two muted Vulkan 1280×720 clients used the staged dedicated server and isolated prediction profiles. Three-player warmup minimum keeps one active player when the second observes. A live two-player round instead entered review. The development input probe holds the ordinary scoreboard button. Both peers and the reconnect received stats for slots 0 and 1. The observer followed 0, switched to free camera and rejoined as an active player.

| Arena | Impairment | Server rejection frame | Retry server / client | Settled Z |
|---|---|---:|---|---:|
| FFA Raven | None | 1436 | 1581 / 1581 | 0.25 |
| FFA Raven | 100 ms, 10 ms jitter, 1% loss | 1596 | 1740 / 1740 | 0.25 |
| FFA2 | None | 2236 | 2378 / 2378 | 160.25 |
| FFA2 | 100 ms, 10 ms jitter, 1% loss | 1530 | 1663 / 1662 | 32.25 |

On impaired FFA2 the rejected local jump corrected to 32.25 at frame 1555. The next local launch led by one frame. Both peers reported 180.39 at frame 1697 and 32.25 at 1800. Evidence under .tmp/jkx/foundations includes owner, observer, server and rejoined logs. The native arena-def audit found the stat viewer flag on Dark Jedi Tech alone among twelve Korriban profiles. Team notice delivery and live Siege class scanning remain outside this FFA check.

## R2 predicted trigger visibility

This resolves the dynamic brush question in [R2 command replay](#r2-command-replay). The scope is the two network clients. Both campaigns keep their own inactive state, source flags and saves. No new snapshot field or local transfer is required.

- Outcast 85f5846 and Academy d71d53e8 expose ordinary teleport brushes in SP_trigger_teleport and suppress spectator-only brushes. CG_BuildSolidList followed by CG_TouchTriggerPrediction considers an overlapping inline model in the snapshot. Academy InitTrigger sets FL_INACTIVE from bit 128. G_SetActiveState changes only the server flag. OpenJK retains that split. The earlier 15582a533 filter suppressed prediction permanently for that bit in both titles.
- [TouchTriggersAt](../../src/game/Entity.cpp "idEntity::TouchTriggersAt") checks the current snapshot sequence before native hull contact. A non-synchronized map entity remains linked outside the received PVS. Q4 stamps it on each accepted snapshot, even without a payload. [PredictTeleportBrushMP](../../src/game/jkx/mp/PredictTrigger.h "PredictTeleportBrushMP") therefore filters only the spectator flag. Academy can show the grey frame before the server allows transfer. A server rejection never predicts a destination.
- CG_TouchItem uses BG_PlayerTouchesItem directly. G_TouchTriggers first searches a 40-unit half width against the placed item's eight units plus one link unit. [PlayerTouchesItemMP](../../src/game/jkx/mp/ItemTouch.h "PlayerTouchesItemMP") accepts the full negative X edge of −50 for prediction while retaining −49 on the server for placed packs. Dropped reach and server dispenser collection are unchanged.
- Both retail CG_DrawActiveFrame paths still submit CG_AddViewWeapon after skipping packet entities. JKX SingleView draws the timed grey and HUD. The presentation owner needs an isolated first-person model pass and a frame comparison with a ranged weapon inside a delayed brush. This is separate from movement and transfer prediction.

### R2 live teleporter qualification

The linked and staged Release game_x64.dll matched at E162D631132ABF2207B47DC2B122012376B8A736405996E97C6FCDA0B874801D. The combat policy, saber sweep and Raven text fixtures passed. Fresh LLVM 23.1.7 diagnostics covered the trigger, player, view and native test translation units.

Run tools/tests/jkx_mp_prediction.py with --compile --teleport jk2 or --compile --teleport jk3 and the usual secondary display and retail paths. The two isolated Pit fixtures use an ordinary brush with flag 128. Academy adds a delayed target_activate. Each run used a dedicated server and one muted 1280×720 Vulkan client with 100 ms simulated latency.

| Arena | Server commands inside before transfer | Predicted view samples | Final landing X |
|---|---:|---:|---:|
| JK2MP | 0 | 18 | 153.3 |
| JK3MP | 92 | 113 | 153.3 |

Both sides recorded one departure and the authored arrival. Continued movement on the lower landing cleared the grey frame. These counts measure the instrumented view path. They do not verify weapon pixels, out-of-PVS traversal or live pickup correction at the exact reach boundary.

### G2 remote ballistic flight

Server-side acceleration now follows the arena rules. The linear unsynchronized client path still needs a first-flight and ricochet comparison under packet loss. See [motion consumers](jkx-systems-source-inventory.md#g2-arena-gravity-and-motion-consumers). No protocol changes.

### G2 authoritative ballistic legs

[Remote arena flight](jkx-systems-source-inventory.md#g2-remote-arena-flight) reuses the reliable speed event with the existing projectile snapshot. Compare delayed, repeated and out-of-order observations with live traces before crediting network qualification.

See [G0 arena respawn and combat settings](jkx-systems-source-inventory.md#g0-arena-respawn-and-combat-settings) for dead input delivery, duel eligibility, falls and Academy wound timing.

See [G0 arena world settings](jkx-systems-source-inventory.md#g0-arena-world-settings) for worldspawn defaults and unchanged campaign and instance paths.

See [G0 effective setting notices](jkx-systems-source-inventory.md#g0-effective-setting-notices) for coalesced edits and map publication.

Resting MP flechette grenades reuse the stopped snapshot fields. R3 retains the unseen pellet transition check. See [G2 impact time and remote rest](jkx-systems-source-inventory.md#g2-impact-time-and-remote-rest).

R3 retains both arena pellet type checks at [G2 observer dependency](jkx-systems-source-inventory.md#g2-campaign-objects-and-observer-dependency). Existing snapshot and reliable event layouts remain unchanged.

## R0 reconnect and retained names

Raven 85f5846 and d71d53e8 reserve a terminator in the 36-byte arena name. OpenJK Academy adds userinfo validation and the first-connect address limit (g_client.c:2457–2478 at 260c59c2). Both SP games retain local identity. Neither runs remote admission.

After 8d8f20779, appending an underscore for every duplicate could overflow the cleaned name or reproduce it after another cleanup. Both arena servers now reserve byte and visible-character space before adding the first underscore and successive numbered suffixes. The shared policy preserves UTF-8 and complete color escapes. On map entry, check retained users in slot order before their entities exist. Preserve existing numeric, server, reservation, mute and bot exceptions. Check two identical maximum-length names through a title switch, then resubmit both accepted names.

The previous Academy changed-port exception is resolved for a verified reconnect. The existing ServerGetClientNum virtual returned slot zero unconditionally. During admission the async server now matches the validated challenge against the same first matching slot as allocation. Require an exact base address and either client ID or port. Only that slot is excluded from Academy's count. The native subscriber cap remains separate. Outside admission the private-slot owner gets the unique active remote ID match or -1. No save, connection or snapshot fields change. With the default limit, test four established clients from one address, a fifth distinct connection, a returning client on a new port and a reused ID at another address. Recheck private-slot accounting on nonzero slots.

## R1 health metadata recheck

The JK3MP release G_ScaleNetHealth (d71d53e8 codemp/game/g_utils.c:1175,1192) and the existing bc64ae027 display calculation agree. ArenaBrushInt rejects health outside 0–65535 before SiegeBrush serialization. There is no reachable brush overflow to fix by changing the wire representation. Both campaigns keep their local pose history. Outcast MP has no Academy health pair.

Academy NPC_Begin sets the maximum after skill selection. The retail Siege Hoth Wampa and R5D2 and Korriban Rancor request showhealth and teamowner 2 without a fixed health key. A remote AI snapshot supplies current health only. D10 NPC replication must supply the actual maximum, team and display flag when these actors become available. Verify the first snapshot after damage for an observer joining late at two difficulties. Keep this dependency separate from the scale formula. Do not infer the maximum from the observed remainder.

## R2 arena command ownership

The pinned Outcast 85f5846 and Academy d71d53e8 CG_PredictPlayerState loops and OpenJK start from the acknowledged state. Native AsyncClient replays pending commands. Game_network installs entityInstance before player state. Unlike the Raven arena, Q4 can transfer a player to another instance before life changes. The frame and life checks used after 15582a533 could therefore reuse a roll, wall intent or lunge from the previous instance.

OwnsCommandMP applies the existing 749f6cad1 Force ownership predicate to the complete local gait sample. Both titles retain the independent authoritative pose, rejection and timing rules from 322128cf5 and 62a302064. Outcast saber retention, Academy slope stops, wall moves and dual attacks retain their distinct consumers. Resetting the local instance tag adds no payload. Neither campaign enters this replay path. At a fixed frame and lifetime move the player between instances during an unacknowledged lunge. Check speed and view lock clear, then install a server flip and verify the authoritative turn still wins.

### R0 through R2 batch evidence

Release 63d90e220 includes ae318c249. The staged client, dedicated server and unified DLL matched the linked binaries (SHA-256 prefixes B17DBA9984D7A5C1, A1BC42A2EF327F0A and 307A5809FBA8D0F4). The combat policy, saber sweep, Raven text and native BSP fixtures passed, including both campaign score inputs. The out-of-band budget check passed with 124 server-info variables and rejected all eight negative controls. Fresh resolver diagnostics found no errors in affected translation units.

New checks cover the reconnect address, ID and port predicate, name suffix collisions through 64 attempts, visible and UTF-8 limits and replayed movement with a stale instance and an authoritative correction. The tests do not establish live admission or correction. Group the reconnect, retained identity, late observer and instance-transfer checks above with Vulkan qualification. R0–R2 retain 27 registered implementations. This pass corrects behavior inside those outcomes.

## R3 confirming posed hull contacts

At d71d53e8 codemp/cgame/cg_predict.c CG_G2Trace and CG_ClipMoveToEntities save the previous winner, install a nearer hull, then roll back on a skeletal miss. CG_G2TraceCollide edits a temporary trace. Its triangle position never replaces the accepted hull position. OpenJK 260c59c2 retains this order. The direct render-model ray in 5cdd68e95 could instead select a different actor where hulls overlap or select a limb outside the body bounds.

For JK3MP precise dynamic sights only, idPlayer::DrawReticle now asks idClip::TracePointFiltered for the nearest accepted bounding hit. ConfirmReticleHitJK3MP rejects a stale actor and tests an available pose against the original ray. A miss cannot tighten the search bounds. Non-actors and unposed candidates keep the hull. The native TranslationTrm callback defaults to null for existing callers, including actual shots, both campaigns and JK2MP. Verify a near hull with a missed shoulder, overlapping actors whose triangles reverse depth order and an obscuring brush. Compare static and imprecise rays separately. V10 still owns the mobile rider camera and fighter targeting. Test-only FX and the disabled mark producer are outside those paths.

## R3 and R4 remote presentation

Raven 85f5846 and d71d53e8 and both OpenJK client prediction paths cut interpolation on EF_TELEPORT_BIT. After 5cdd68e95 Q4 could count the first move following a remote reset as a correction to a frame already predicted. A correction above 64 units snapped for one frame but left both error vectors available to the following tick. ResetRemotePoseMP now starts remote history one frame earlier and PredictionErrorDecay discards those vectors on a valid remote snap. Local prediction and SP remain unchanged. Check two frames after a large correction and after exiting follow with net_predictionErrorDecay 112. A short same-yaw transfer still needs an actor-specific transport marker.

The JK2MP Master carrier flag originates in the mode-specific pickup in CODE-mp/game/g_client.c:245. The mode and transfer owner are absent. Test visibility at the 2500-unit boundary after a carrier swap when game modes provide that state. Academy disables the carrier branch at g_active.c:1161.

Both DeathmatchScoreboardMessage paths consume the entity powerup mask. Both w_force.c implementations set PW_SPEEDBURST for the first 100 ms of the 300 ms dodge and PW_DISINT_4 for throws and Grip. Academy also sets PW_PULL. Outcast uses its slot for haste. ClientEndFrame expires entries strictly after the deadline. OpenJK retains that ordering. ClassicScoreRowsMP now projects those bits from the observed player timestamps and enhancement event on the Force presentation clock. This extends 2125baa13 and 17a2294ef without changing row transport, flag carriers or team recipients. Verify deadline equality and the following tick. Exact shield flashes depend on the combat owner's damage-based timer. A cancelled dodge, the Speed tail and unseen changes outside PVS need authoritative powerup history. Q4's decorative shield duration cannot supply it.

## R5 stationary command ownership

Outcast MP 85f5846 CODE-mp/game/g_weapon.c:3168 and Academy MP d71d53e8 g_weapon.c:4832 check the mounted gun index. Academy g_items.c:1789–1850 reads the owner's current attack in EWebThink. In JKX (3cddbac6b, 4f4dc4c2c) BeginMove can stop forwarding commands during an input lock while the gun continues ticking. Both arena titles now check the reciprocal gun link, player lifetime, instance and input eligibility in [Command](../../src/game/jkx/mp/vehicle/ArenaEmplaced.cpp "jkxArenaEmplaced::Command"). Academy's [Think](../../src/game/jkx/jk3mp/vehicle/EWeb.cpp "jkxEWeb::Think") clears the attack latch and releases the firing pose while control is suspended.

Both SP titles keep local mounting and reset stale input on driver changes. Neither SP path uses these arena rules. See [R5 rider command routing](#r5-rider-command-routing) for Academy mobile replay dependencies. Recheck a held trigger through a lock, a seat change and respawn in both arenas, including a deployed Academy gun.

### R3–R5 batch checks

LLVM 23.1.7 Release through ba957b830 passed combat policy (including remote pose reset, Force row deadlines and mounted command gates), saber sweep, Raven text, RBSP, both campaign score profiles and the connection reply budget fixture. Linked and staged SHA-256 prefixes matched for the module (6570DFAA002D8D1B), client (4F58D533FED245D2) and dedicated server (54F8C1F3DF929CF6). Fresh diagnostics and staged formatting covered the changed paths.

Pending grouped Vulkan checks include pose occlusion, observer correction, team row changes and held fire across input loss. The fixtures do not qualify live replication or V10 mobile replay.

## G0 Academy public projection

[Public settings](jkx-systems-source-inventory.md#g0-academy-duel-and-public-settings) use the existing server ping and accepted identity. Check server-only escaped output and repeated identities on reconnect. No new snapshot or connection fields.

## G1 Academy replica lifetime

[Two-client slot reuse](jkx-systems-source-inventory.md#g1-academy-npc-slot-reuse) exercised authoritative teardown and generation-based replica replacement with an outstanding order. No change to network payloads. Mobile vehicles remain under R5 and V10.

## G2 late observer flight ambiguity

Outcast 85f5846 game/g_missile.c:148 and Academy d71d53e8 codemp/game/g_missile.c:163 change shrapnel to gravity at the first bounce. OpenJK codemp:169 keeps the change. Reflect and deflect retain the current trajectory type, including gravity on a later redirected ricochet. Both campaigns sample locally.

In JKX the speed event from 8dbcb22de carries exactly 96 payload bits for generation, time and speed. Both Force and saber deflection reach RedirectMissile. A self-push can retain the same owner. The first bounce path in b611a6067 also publishes a new leg with a positive speed. A speed record remains eligible on subsequent legs, and only the latest record reaches a late joiner. Neither its presence nor a change in owner identifies the first bounce. STUCK from 9f316acee identifies a stationary grenade and cannot describe a moving pellet.

R3 owns this missing observation. Preserve existing snapshot fields and speed messages. Any additional event needs a compatibility decision, first-bounce time scoped to spawn generation, delivery to joining and changing instances, and rejection of stale records after reuse. Test event-before-snapshot and snapshot-before-event as well as late visibility and redirection after a bounce. Compare position and vertical velocity at matching server times. This review does not qualify remote pellet flight.

## G3 remote pain after resume

[Two-player Vulkan checks](jkx-systems-source-inventory.md#g3-and-g4-command-and-credit-checks) compared the two server pain events against the observing client by life, remaining health and direction in each arena. The intervening hit after time-in still dealt damage. It did not trigger a third event. No snapshot or reliable event format changed.

## R0 live password and name collisions

The two SP paths retain local identity. Neither enters remote admission. For both arenas, run `jkx_mp_prediction.py --foundations` with `jk2/ffa_raven` or `jk3/ffa2`, plus `--latency 100 --jitter 10 --drop 1`. The clients use the same test credential with different capitalization on the rejected and accepted requests. Check the game denial before any identity assignment. The initial rejected join is distinct from the later movement veto. Check full-length duplicate names and the server's actual endpoint records, since Q4 can use ephemeral client ports.

The case check follows Outcast release 85f5846 and the OpenJK Academy correction at 260c59c2. The Academy release d71d53e8 disabled this check. JKX 8d8f20779 enforces it in ServerAllowClient. Admission precedes reliable userinfo. The accepted name limit combines Raven's 36-byte buffer with native moderation's 32 visible characters. The collision rule from ae318c249 reserves room for the suffix. This exercise covers a clean disconnect followed by a new connection. It does not test replacement of a still-occupied slot at capacity, the Academy address cap or independent private credentials.

At 85919819a the Release client, dedicated server and unified DLL matched the staged binaries (SHA-256 prefixes 48A1290A8A722B8E, 3861B9637BE2FCFA and 687F38B60728D461). Two muted 720p Vulkan clients on the secondary screen used isolated profiles per arena. Both wrong-case attempts printed Invalid password before a successful connection. The second player kept the underscore as character 32 and retained the same identity across UDP ports 60044 → 58241 on Imperial Labs and 57886 → 58100 on FFA2. Both peers saw the score rows. Follow, free camera and active rejoin passed. Server and owner observed the retry on the same frame (1736 and 1750 respectively by arena). For each captured log the admission check rejected a reused endpoint, a duplicate accepted name, a missing denial and a collapsed identity pair.

### R1 and R2 follow-up findings

* R1 and D10. Academy NPC begin establishes the maximum after difficulty selection. AI_Network sends signed short current health. Check first observation after damage and PVS return at 40000, 33000, 32767, 1 and 0, including team and display eligibility. The equipment replay hook at 66904d502 is a possible handoff, pending a transport decision. Native brush limits remain independent.
* R2. The instance check in 63d90e220 covers gait. Review the separate pending disruptor charge from 25215f25d and impulse replay from 148904732. Hold frame and life fixed across instance transfer. Check horizontal movement in Outcast, negative upmove in Academy and unacknowledged activation in both against same-instance and acknowledged controls. Exercise held input versus missing commands separately with the server timeout below the connection timeout.

## R2 replay across native instances

Outcast 85f5846 and Academy d71d53e8 PM_AdjustAttackStates and generic_cmd evaluate the current arena command. The OpenJK prediction loop still starts from authority. Raven has no Q4 instance transfer between two samples of the same lifetime. Neither SP title enters multiplayer replay.

The gait correction in 63d90e220 left two histories independent. In 25215f25d a scoped charge could suppress movement even after native arena transfer. In 148904732 an unacknowledged impulse could replay a power or equipment selection in the destination. Both local histories now record the native instance alongside frame and life. [ScopeZoom](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ScopeZoom") checks it before applying the existing title rules. [PredictImpulse](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PredictImpulse") records the origin and [AdjustClientSpeed](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::AdjustClientSpeed") checks it before replay. The admission decision and authority receipt counter retain independent vetoes. No snapshot, command or save payload changes.

ReplayArenaInputMP distinguishes a lateral crouch from an active charge. Outcast horizontal suppression and Academy crouch cancellation must disappear on a different instance, life or ring-buffer generation. A refused, acknowledged or older impulse remains ineligible even in the current instance. This deterministic check does not claim a live transfer during the same command.

## R1 and R2 foundations qualification

R1. The retail Academy MP maps distinguish the Korriban Rancor with a visible bar from the Desert Rancor without one. A profile identity cannot distinguish those spawners. Hoth Wampa and R5D2 also request bars. All three displayed spawns specify teamowner 2. At skill 0/1/2 the staged Wampa maximum is 800/1000/1200, the Rancor 2000/2500/3000 and the R5D2 100. Their current values fit the existing signed short. The actual maximum depends on the skill at successful Begin. Neither the accepted skill nor the extra spawner parameters travel with the shared actor definition. A late replica at 600 health is ambiguous. D10 owns the per-spawn and visibility handoff before the HUD can use this data. Check showhealth, maximum and team after blocked spawn retries, damage and PVS return at two skills. Preserve the Outcast payload and campaign state. No network extension was introduced here.

R2. The Release build at 7000f4f79 passed the combat policy with ReplayArenaInputMP, saber sweep, Raven text including both score inputs, BSP and the server-info budget with eight negative controls. Warm diagnostics were clean for the player and native test driver. The linked and staged SHA-256 prefixes matched for the client 5A7A52D43ECD73DA, dedicated server 0A717E5ABEA016E0 and module E5215A4CDA6FBECC.

Use `jkx_mp_prediction.py --foundations` with the arena and `--stale-commands`. Verify two active players before enabling the two-second duplicate-command limit. The first staged runs saw spectators before packet loss. Map load can precede player identity confirmation. Those attempts supply no timeout evidence. The fixture now waits for both identities and requests play explicitly. Native inactivity is off. Only client two drops packets, and the connection timeout stays at 240 seconds.

The first explicit spectator toggle on Imperial Labs hit Q4's eight-second throttle. The final fixture waits eleven seconds and requests Play without toggling. Both isolated, muted 720p Vulkan pairs on the secondary screen passed. Server gait samples showed forward 127 continuously for over two seconds with both clients playing. On Imperial Labs, the last held sample checkpoint, early loss, spectator and return reports were 31376, 32896, 35856 and 43120 ms. FFA2 reported 32320, 33696, 36736 and 44016 ms. Slot zero stayed active. Slot one remained in game, confirmed the replicated spectator state after traffic resumed and returned to active play without reconnecting.

## R3 Academy NPC Sight

Raven d71d53e8 codemp/game/NPC.c (NPC_Think and CorpsePhysics) calls ClientThink for active NPCs and visible bodies. The ET_NPC exception in g_active.c:3454 reaches G_UpdateClientBroadcasts at 3491. The release picks the first eligible sorted Sight player and then checks the cone. OpenJK's later loop considers multiple viewers. Retain the release ordering. The original snapshot code excludes unlinked and no-client subjects. [SightBroadcastMP](../../src/game/Game_network.cpp "SightBroadcastMP") now accepts visible synchronized Academy NPCs in the recipient's instance. It preserves player and PVS checks and does not add a message. The Outcast Master rule still depends on the carrier owner.

On the client CG_G2Animated routes ET_NPC through CG_Player. Both the release (cg_players.c:8514,11120) and OpenJK set the NPC client team to neutral. The common projection rejects a stale, hidden, model-less or foreign-instance subject. Only JK3MP scans Academy NPCs and displays their neutral yellow shells, including Siege objectives with a separate team owner. Rank one keeps the depth test. The next two ranks can see through walls. Neither campaign enters this arena path.

The Release policy and BroadcastTest gates passed with fresh diagnostics. With the R4 scoreboard changes also present (module SHA-256 prefix DE5447C7AF9C0355), `jkx_npc_replication.py --sight` ran two isolated 720p Vulkan clients with 100 ms simulated latency. An initial run attempted activation while spectating and supplied no coverage. After waiting for admission, both the first viewer at rank one and the late viewer at rank two submitted neutral yellow images for R5-D2 and Wampa. Only the latter requested through-wall depth. Both stopped with cg_auraShell off and resumed afterward. R5-D2 and Wampa spawn IDs and animation start times matched authority. First-client Wampa travel matched the server at 417.54 units. This checks projected geometry submission and replica history. It does not isolate a closed portal or prove pixel visibility.

## R4 review membership and notices

The Raven scoreboard paths at 85f5846 and d71d53e8 group scores by session team. Native Q4 GameState moves finalists to spectator cameras. Since 2125baa13 the Classic rows could mistake that camera for a voluntary departure. [ClassicScoreRowsMP](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ClassicScoreRowsMP") now uses IsRankedParticipant for connected players. Its admission, team and Duel contender tests still exclude observers and the queue. A connecting row keeps its existing camera state.

Both rvGameState::GameStateChanged and rvStatManager::ReceiveAllStats call [ShowStatSummary](../../src/game/MultiplayerGame.cpp "idMultiplayerGame::ShowStatSummary") during review. The stock summary from 50dae6314 preempted the Classic board even after the row correction. Classic now lets DrawScoreBoard show the final table. Stock retains its native summary and the native arena campaign keeps its victory presentation. Neither SP path receives multiplayer statistics. No scoring or message format changed.

The Release client, dedicated binary and module matched the staged SHA-256 prefixes 176041CBA1F9430D, 5A03B6152A909C14 and F254324271F5E4D8. Fresh diagnostics, combat policy including review membership, saber sweep, Raven text with both score inputs, BSP and connection budget passed.

Both `--team-review` and `--team-notices` in jkx_mp_prediction.py passed for jk2 on FFA Raven and jk3 on FFA2 with isolated muted 720p Vulkan clients. A listen host activated a five-point target_score during Team DM. Both players entered spectator cameras without requesting spectator status. The host and remote board each kept teams red and blue in 5–0 order. The first Academy attempt before changing ShowStatSummary had the same authoritative result but no Classic rows. A separate target_print sequence moved the second player from blue to voluntary observer to red. The remote received blue and public, then only public, then red and public. The host received red, private and public each time. This covers actual notice delivery and team changes. Siege class reports and closed-portal expiry still require a staged Siege arena.

### R5 mounted input qualification

Fixed guns exercise the replicated occupant boundary only. Both arena titles resolve the gun, slot, spawn generation and life before accepting client controls. Release clears reciprocal occupancy and the same-life server alone stamps the cooldown. The added prediction log distinguishes authoritative entry and exit from replica bind and unbind. It attributes stale exits to the old slot without borrowing a replacement weapon. Barrel alternation and the shot deadline retain the existing command path (ba957b830, 3cddbac6b).

Academy E-Web is separate. Raven d71d53e8 g_trigger.c starts a fatal fade. ClientThink_real copies the user command for Pmove, bg_pmove.c clears that copy, and g_items.c EWebThink still consumes the original primary bit. OpenJK retains that distinction. JKX BeginMove bypassed Command and left the last attack latched. Think now samples the owner's original primary during the fade only. Normal admission, death cleanup and fire timing stay with the gun. Check release and renewed hold during the fade separately from stationary seat handoff.

Both network.vehicle-replay outcomes remain missing for JK3MP alone. V0 owns mobile profiles and V1 owns seat identities, attachment and ejection. V10 must carry pilot command time, replay movement and swap or revoke pilot authority through death, latency and snapshot loss. Native controller slot and spawn ID alone cannot do this. Neither SP save path nor JK2MP adds an Academy pilot stream.

#### Fixed-gun handoff results

Release 8147EC4795408C35 (linked and staged game DLL SHA-256 prefix). The policy, sweep, BSP, Raven text, both score catalogs and server-info budget fixtures passed. Fresh resolver diagnostics covered the MP player, both gun owners and combat test. The changed block refresh retained sharing evidence and reported no stale targets.

`tools/tests/jkx_mounted_mp.py` used a temporary contact arena overlay, single dedicated client at 100 ms simulated latency, isolated profiles, muted 720p Vulkan. A standing operator faced a gun on a 16-unit firing step. Outcast mounted at 17424 ms and exited at 20048 ms, Academy at 17936 and 20576. Both produced 11 alternating authoritative shots, one server exit and final replica release. Replaying a backward command after older occupied snapshots repeated the local bind and release, with no second server event. The retained weapon slots were 0 and 2 respectively. This checks command ownership without the retail chair rig. It does not exercise E-Web fall input live. A separate experimental nonlevel spawn showed a client view at 30 degrees and an authoritative Use trace at zero. R2 owns checking spawn angle deltas with explicit pitch input before attributing this to mounted movement.

`jkx_foundations_sp.py --seats` ran both isolated Vulkan courses on the same module. JK2SP walker occupied 2320–5552 ms and JK3SP speeder 2160–5152 ms, each returning to on-foot views. These are control regressions. Neither exercises the Academy MP pilot path.

### R2 angled Use regression

The R5 discrepancy reproduces through `jkx_mounted_mp.py --pitched`. The client starts at 15 degrees and sends an additional ordinary downward key input. Compare its settled view against the authoritative use trace and every mounted shot below the pitch clamp. Before correction on 778E068B3B854C34, JK2MP saw 16 degrees and fired at 1, JK3MP saw 25 and fired at 10. Only the authored offset disappeared. UsercmdGen delivers relative pitch for JKX, where bit 12 means Use. Q4 uses the same bit for absolute tracked aim. The server and replay guard introduced with 6521766f1 excluded SP movement hulls only. The received pitch and snapshot layout already suffice.

#### R2 angle ownership correction

Outcast MP bg_pmove.c:3803 and Academy MP bg_pmove.c:7980/8026 add the command to the player delta before clamping. OpenJK SP bg_pangles.cpp:455/1498 uses the same relative input. Native tracked aim is absolute. Keep that decoder restricted to the native command layout, including the radial selector, seat adjustment, body turn and snapshot facing. JKX Use cannot clear pitch or roll. No changes to snapshots, saves or SP movement bounds.

Release 15D6E231F9034631 matched the staged DLL. Combat policy, saber sweep, RBSP, Raven text, both score catalogs and the connection budget fixtures passed. In isolated 720p Vulkan loopbacks at 100 ms latency the first pitch divergence disappeared. JK2MP went from 15 to 26 degrees and JK3MP from 15 to 25. The authoritative use trace and all 11 shots in each retained the corresponding angle through replay and dismount. JK2SP walker mounted at 2224 ms and released at 5472 ms. JK3SP speeder startup twice hit a separate Vulkan 2D draw failure before control. Dumps 071736 and 071904 show renderer-vk_x64.dll +0x2da96d (44FC86E3BBCEA084), VK_Exec_DrawAmbientStages reading condition register 22. In both, byte two of the queued register pointer was zero where the material had a nonzero byte. The symbol map was reproduced with identical machine code. Recheck this course before campaign closure.

#### R2 Vulkan loading regression recheck

GUI-only loading frames recycle frame storage while the 3D view number can stay unchanged. Interaction cleanup could therefore invalidate a previous view light in storage already reused for a GUI surface. The write offset fits both corrupted pointers above. The watchpoint did not capture the writer directly. Receiver lookup and invalidation now require an active view and matching frame and view numbers. Persistent interaction tracking still runs between views.

The staged Release game 1530CCDBB21F57E8 and Vulkan renderer 46C7C8D8AFC0D4CA matched their linked outputs. The shadow compatibility checker passed. Three isolated JK3SP speeder runs completed loading, mounting, travel and release (8d2a9e92, 43899ed1, fa37dbaa). This checks the SP regression only. Mobile Academy MP seats still depend on vehicle replication.

### V1 mobile seat replication

See also [V5 pilot correction](#v5-pilot-correction) for the driving pose after boarding.

The position snapshot carries the weapon index. The Academy ground mount adds the pilot spawn ID and life, skin index, health, speed, turbo deadline, boarding pose, start and deadline, and airborne bit. The field widths total 235 bits before delta encoding. Existing player and stationary gun payloads stay unchanged. The snapshot path reviewed at 11a6cf656 now includes the local or followed pilot's mount.

ResolveMountMP checks the driver joint, spawn ID, life, arena instance and stale state together. SetMountReplica updates local occupancy without replaying boarding scripts or attacks. Check late delivery in both orders, pilot replacement, reconnect, spectator follow and PVS loss at [V10 qualification](jkx-vehicle-source-inventory.md#v1-seat-ownership-and-transfer). This is a source review only.

### V5 pilot correction

[PredictMountJK3MP](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::PredictMountJK3MP") extends the V4 local walker gate to speeders and animals. Only the matching live and bound local pilot replays movement. The server owns boost effects and impacts. Ground mounts send a zero boarding deadline during driving. The two pose bits then carry the brake state, which the reader restores before replay. A positive deadline retains the original boarding pose. The 235-bit extension, native player state and JK2MP payload widths stay unchanged. At V10 compare held brake, rejected boost, late joins during boarding and release under packet loss. No live evidence is claimed here.

### V6 fighter replay

The Academy arena pilot runs [local flight](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::PredictMountJK3MP") after driver identity and boarding checks. The hidden cockpit uses the existing two pose bits for wings or gear. A tagged timing word contains the active suspended release deadline or signed strafe history. The drop branch returns before strafing. Boarding retains its separate deadline. Ground seats and Outcast keep their encoding. A replica restores oriented bounds while the local pilot retains the obstruction veto. V6 timing and hull assertions passed. At V10 check an obstructed bank, drop expiry, correction during strafe and late join against the [flight inventory](jkx-vehicle-source-inventory.md#v6-fighter-flight).

### V7 mounted weapons

Academy local replay advances rider intent after seat input. The server owns bank state, projectile launch and damage. Remote presentation consumes the accepted rider and weapon state. No new snapshot fields. V10 must compare E11 ammo, fire deadlines and left/right poses under correction. No dedicated remote side or alternate-shot bit exists. See [passenger dependencies](jkx-vehicle-source-inventory.md#v7-mounted-weapons).

### V8 vehicle damage

Only Academy mount snapshots reserve byte 255 before the skin selector and append a packed shield, damage and removed-parts word plus the absolute shock deadline. An old selector fails the marker check. The new reader replaces only component suppression bits during correction. Use matching server and client builds. Native Q4 player payloads and Outcast snapshots are unchanged. [V10 checks](jkx-vehicle-source-inventory.md#v8-vehicle-damage) include late join and correction.

### V9 exceptional flight

Only Academy MP fighter records carry the version 9 extension for angular bounce, debounce and forced travel before the pose. Use matching peers. V10 checks pilot replay and observer correction. See [vehicle evidence](jkx-vehicle-source-inventory.md#v9-exceptional-flight).

### V10 mobile replay

This revisits both R5 findings for Academy MP. In codemp/cgame/cg_predict.c, CG_Piloting selects the pilot, CG_PredictPlayerState restores the snapshot vehicle state, aligns command time and replays the pilot command. The Outcast arena has stationary guns only. Neither campaign enters this prediction path.

JKX keeps Q4 command buffering and native binding. After the local player submits seat input, [PredictMountJK3MP](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::PredictMountJK3MP") checks spawn ID, life, ownership, bind, health and boarding time before advancing the hull. The snapshot reader restores motion, fighter impact and travel clocks. The observer resolves the same seat without issuing movement. A stale seat or changed owner releases the local copy. The R5 missing finding is superseded for single-pilot replay. Passenger takeover remains partial until the vehicle seat owner supplies a second position and replicated generation. Check a pilot/passenger swap with a dropped exit snapshot and reject the previous pilot's input.

The native position writer inherited from 191be917b used a signed -1 for no onboard Q4 weapon. The delta reader returns unsigned 7 and validates the weapon count. Writing 7 explicitly preserves the three wire bits, avoids an overflow warning and lets unchanged empty seats compare equal. JKX mounted weapon banks remain independent. Check the observer, server and pilot with the [fighter loopback](../../tools/tests/jkx_fighter_mp.py).

The V10 Vulkan observer run on b02b7e5ec (4A93A4D5E9F5) used 100 ms latency and 320 ms of 100% pilot packet loss. A separate spectator joined with ui_autoJoin disabled to avoid spawning on the pilot. Both clients tracked entity 40, saw pilot visibility change from visible to hidden and back, and settled at Z 232.25 with 1496 hull after four impact damage. The server recorded one admission at 37632 and one voluntary release at 43712. The previous unarmed-seat run emitted 1576 unsigned overflow warnings. The corrected run emitted none.

With zero impairment and --death, the initial command left the hidden pilot alive. On the [corrected build](jkx-modes-source-inventory.md#v10-mounted-death), both clients saw the pilot return to view separate from the ship, with one forced release at 55264 and no subsequent pilot drive. A passenger swap remains outside this one-seat test.

### V10 ground shock correction

[Occupied ground replay](jkx-vehicle-source-inventory.md#occupied-ground-replay) compares emitted commands after a pilot-side drop window on two JK3MP mounts. The deadline matched on all 530 sampled forward ticks. Four individual input or motion samples differed. The remote shooter observed damage without running local mount prediction. Match pause still needs a deadline-shift check across both seats and the server.

### Dedicated pause authority

V10 exposed a native Q4 mismatch in both MP variants. The local console routes pause and timein through ExecuteTrustedLocalMatchOperation. The handler and capability policy accepted these operations but the transport list in [ExecuteInternal](../../src/game/mp/match/MatchOperations.cpp) rejected both with reason 3 before reaching them. The dedicated principal now admits just these two additional opcodes. Session identity, reserved binding, authorization, phase and revision checks still apply. Network requests still need their own transport participant. Neither SP title enters this dispatcher.

The native mp_match_operations_contract exercises pause, resume, absent local authority and an invalid binding generation. The JK3MP occupied walker entered phase 3, froze, counted down and resumed from the dedicated console. JK2MP still needs a live console regression. No separate mapped JKX decision target or score changed for this inherited transport gate.

### Timeout trigger release

R5/V10 regression observed before 503d70805 in JK3MP. Run `jkx_ground_shock_mp.py --pause-on-hit --family swoop` with 100 ms latency. On a pause 48 ms after the hit, client 1 logged one shot at frame 3097. After timein the server fired again from frame 3555 at 32-frame intervals until four rounds remained. Extra hits prolonged the shock. The reproduction is timing sensitive and the immediate walker run did not repeat it. Waiting 350 ms for release isolated the [vehicle timer check](jkx-vehicle-source-inventory.md#occupied-shock-through-timeout). Keep both checks. Trace command buttons and weapon latches across frozen frames in the MP player and native command transport. Require one accepted shot and eight ammunition consumed on both sides. Check JK2MP separately before attributing this to shared execution.

### Timeout release qualification

503d70805 reconciles the [primary latch](jkx-weapon-source-inventory.md#timeout-trigger-release) in the shared MP combat path. On a dedicated server and two muted 720p Vulkan clients with 100 ms simulated latency, the shooter held attack for 1100 ms through the pause and released while the replicated world reported frozen=1. The server entered active play before pausing and returned from countdown before the final shot count. Linked and staged Release game_x64.dll SHA-256 matched at `55AD352ED82536CA66808DA93A59789A07C2F18A95ABE90FF3FF96CF9F85F054`.

| jkx_ground_shock_mp.py | Server and client shot frame | Cells before → after | Result |
|---|---:|---|---|
| `--pause-on-hit --family swoop` | 3083 | 100 → 92 | One projectile, no repeat. Swoop shock shifted 6816 ms. 262/265 drive samples matched. |
| `--outcast-release` | 2737 | 300 → 292 | One projectile, no repeat. Dedicated pause and timein succeeded in JK2MP. |

The initial 250 ms log polling interval allowed a second local prediction before notification in one Academy run. Polling at 10 ms requests the timeout earlier. The test checks both shot counts and fails on duplicates. This does not verify cancellation of an already predicted shot when a late pause arrives, or secondary charge behavior. Both SP paths retain the previous edge condition and were not launched.

### Vacated seat prediction

[V10 timeout re-entry](jkx-vehicle-source-inventory.md#vacated-seat-qualification) verified both the former pilot returning and a second client taking the empty seat. In each run the authority and new driver emitted post-admission commands while the observer did not. The seat snapshot format is unchanged. Passenger promotion is still unverified.

### Lambda replica ownership

V7 extends network.vehicle-replay.mp.v10 in Academy MP. The native position payload carries weapon selection. Additional hidden seats have no position weapon and use the actor bind already sent by Q4. Both snapshot directions still process the original position count. [Replica resolution](../../src/game/jkx/jk3mp/vehicle/Seat.cpp "jkxMount::ReplicaSeatMP") reserves zero for a matching pilot spawn ID and life. A matching spawn ID with the wrong life cannot fall through as a passenger. Stale replicas and pilot changes release local controllers. Bound passengers have no steering, attack or link request through MountCommandJK3MP. The native player, vehicle and JK2MP packet layouts are unchanged. This design does not identify a particular gunner position remotely.

[V10 two-client replay](jkx-vehicle-source-inventory.md#lambda-handoff-qualification) confirmed consistent pilot exit, hidden passenger promotion, lift and landing on the same shuttle with 100 ms latency. This check covers live connected clients only.

### D6 special FFA rules

The existing capability handshake now advertises revision 2. Require it for Academy and Outcast sessions requesting special rules. The two endpoints use replicated map settings, never a delayed match view. In special FFA the objective state precedes predicted state (23 bits for Holocron or one for Master). Ordinary Outcast adds no fields. Verify cross-revision rejection and equivalent replay after pickup, death and late join. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

## X1 effect replay

For `presentation.effect-bezier/rule` and `presentation.effect-cylinder/rule` on JK2MP and JK3MP, the local shot and confirmed actor hit use the existing HitScan pass flags. Academy concussion always uses the shot pass. Remote smoke and impact rings use the client presentation clock during prediction rewind. Frozen server frames and new client frames shift local start times once. Ring lifetime uses an independent seed. No snapshot fields changed. Check a rewound miss that becomes a confirmed actor hit and a pause longer than the ribbon lifetime on both host and remote views. See [particle geometry](jkx-presentation-source-inventory.md#x1-particle-geometry).

## X4 mounted poses and holds

- **Academy arena.** CG_G2Trace confirms the nearest hull candidate against its pose. The hand, emplacement and E-Web paths from H17 and X1 already feed that filter. CG_CalcVehicleMuzzlePoint uses vehicle orientation for hidden pilots and adds height minus 24 for the walker. Visible riders keep personal weapon aim. For precise fighter aim above 20,000 units, trace again from the camera toward the full ray endpoint and apply the shared weapon distance test. The additional trace never changes authoritative shot damage.
- The converted definitions have no nonzero cameraAlpha. The sole assigned passenger turrets require the missing YT-1300 rig and identified passenger seats. Recheck averaged muzzle transforms when both are available. Of 376 effective retail effects only test_sparks and test_wall_impact requested Ghoul2 collision and decals respectively. Registration alone does not demonstrate a gameplay invocation. Preserve native BSE and leave experimental effects outside the reticle claim.

## X7 commands and announcements

Raven 85f5846 CODE-mp/game/g_active.c G_UpdateClientBroadcasts selects the Jedi Master for each observer within 2500 units and 100 degrees on both axes. Academy d71d53e8 comments out this carrier path. JKX follows the restored OpenJK 260c59c2 carrier check with an exclusive distance boundary for its opt-in Academy Master mode. Both titles retain the pinned first-ranked eligible Sight viewer stop, including on a miss. OpenJK's later all-viewer Sight change is separate.

The R3 Sight path in 5cdd68e95 preceded the D6 carrier in 93cd67ad2. MasterBroadcastMP now uses the live carrier and actual same-instance snapshot recipient in WriteSnapshot. Native visibility and the snapshot layout stay intact. Check transfer with two observers outside the ordinary PVS. The arena team ballot uses a new reverse direction on the existing team vote reliable opcode between matching peers. Demos and repeaters do not receive private tallies.

## X7 follow scores and rotation

JKX arena death notices use additional values of the existing Q4 method byte for distinct obituary causes. No new fields, packet length, snapshot or save changes. PlayerDeath, SendDeathMessage and ReceiveDeathMessage recover the underlying method for scoring, bots, icons, match logs and stream events. The server and client demo markers also keep that original method. Legacy untagged weapon, world and telefrag values still decode directly. Older clients lack labels for the new methods. Use matching builds. Check all 17 base IDs with each supported cause, then compare remote and listen notifications.

The final prediction frame records lag history while the scoreboard owns the draw. No native delayed-snapshot flag, historical Duel winner or independent off-screen duelist health field is introduced here. See the [presentation findings](jkx-presentation-source-inventory.md#x7-follow-scores-and-rotation).

## X10 impacts and damage

Academy MP seat zero accepts commands only from a living, bound, reciprocal pilot. A passenger has a distinct position, shares the hidden attachment and does not drive. Eject clears both command samples, charging and lock before promoting the first surviving passenger. A missing earlier passenger must not hide a later occupant. The controller and player bind must agree after snapshot restore before prediction. Check a charged disconnect, gaps in passenger order, stale PVS and death followed by rapid re-entry.

A new Academy hull gauge event carries pilot spawn ID, life, two round counts, lock, link and warning flags and the warning deadline. Per-instance changes coalesce ordinary ammo updates at 150 ms. Ownership, warning, link and lock transitions bypass that throttle. ServerApplySnapshot sends current values on acknowledged replica entry. The client matches pilot and life before applying feedback. This event requires matching builds for the new display and leaves existing snapshots unchanged. Check remote pilot fire, late join, timeout and reconnect. Outcast retains its existing MP paths.

## XL10 integration

Team pickup icons reuse reliable equipment messages. Remote station and asteroid health remain open. See [XL10-19](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL390 Video warning and flight replay

Raven G_BounceMissile switches reflected shrapnel to gravity. The world speed event now distinguishes equal-speed linear redirects from moving gravity legs, including late arrivals and join replay. Launch and RestoreForceMissileMP resample by spawn and command time without a second fuse. Test unseen bounce and first visibility with matching peers. Terminal impact-only snapshots remain a separate limitation. Academy MP attack takeoffs use cg_jumpSounds and one jump voice per fresh life and command. Check dual takeoffs and correction replay. Outcast keeps unconditional jump audio. Authoritative rejection of predicted cues remains separate.

### XL405 More Video and arena admission

SV_DirectConnect in the pinned JK2MP and JK3MP servers checks challenge latency outside LAN. OpenJK removed the ping filter. Classic Advanced edits both limits and Academy reconnect delay. JKX samples the first valid connect per challenge, preserves native retry handling and keeps the two-second reconnect floor. Validate remote rejection and repeated prompts live. Downloads remain disabled.

### XL410 Classic menus and arena effects

Both MP CG_Special paths call FX_DrawPortableShield each visible frame. Retain each native oriented line for 50 ms with its own pain shader. Viewer and instance gating, expiry, pause and restart govern scope. The native pool isolates lines from unrelated effect eviction. Verify overlapping samples, damage, expiry, late join and free or follow spectators live.

Academy MP g_misc and Q3_Play permit a named misc_model_breakable to receive AFFECT and PLAY_ROFF. Use authored visual angles in script reads, writes, first frame and loop. Server Think advances playback. Native static pose encoding carries visual orientation without rotating the collision box. SET frame cases in codemp g_ICARUScb explicitly reject SP frame operations. No retail MP PLAY_ROFF caller located. Test custom receiver, replacement and late join. Brush receivers, remote cues and ET_NPC rig setup remain separate.

### XL411 Server information and frame events

Raven bg_slidemove PM_VehicleImpact and OpenJK keep m_iHitDebounce in local Vehicle_t. Permit piloted speeder brush slowdown on the owning client and keep damage and impact feedback authoritative. Retain the overlapping 200 ms contact across a snapshot, discard future or previous-pilot contacts and shift retained deadlines on pause. No packet change. Check two clients before contact, at expiry and on pilot change. ET_TERRAIN still requires world collision from RMG.

### XL412 Classic passwords and world effects

Academy MP CG_VehicleEffects revs on stopped to positive speed. Listen hosts sample authoritative speed, remote riders sample snapshot edges. Clear stale state on loss of visibility. Check first visibility, reverse and repeated predicted commands independently of mounted muzzle effects.

### XL413 Classic favorites and actor feedback

Academy MP Board plays the ignition cue on each accepted rider. Retain the ambient loop across promotion, reconstruct from pilot identity after PVS entry and release on disconnect. CG_VehicleEffects tests the listener, relative velocity, distance and two-second deadline for flybys. Check pause, spectator, boarding, late join and instance transfer. Terrain and missing turret assets remain separate.

### XL416 Classic host and simulation

Academy MP PM_CheckWaterJump checks the lower obstruction and rejects any upper contents in the pinned release. OpenJK narrows the latter mask. ProcessGroundJK3MP and FinishHoverJK3MP handle launch, timed gravity, support and release. A separate hull event synchronizes the expiry on change and initial active visibility without extending snapshots. Check correction, pause, initial visibility, landing and stale reset with two clients. This does not resolve RMG or other vehicle families.

### XL417 Classic play and solo

Academy quickgame.menu selects the arena before quickgame2.menu rules and QuickBots. StartMenuServer hands a validated local Academy session to SpawnServer_f. Local commands and bots remain active without binding a host socket or sending master heartbeats. Check Solo, exit and subsequent public hosting including engine reload. Outcast keeps its own host route.

### XL420 Multiplayer modes and event dispatch

Outcast and Academy MP use one per-life and command takeoff admission including Academy saber hops. Preserve immediate prediction, suppress local echoes and let each Academy listener choose cg_jumpSounds. Native EVENT_JUMP carries the spawn ID but no command time. Network prediction must distinguish loss from authoritative rejection before cancelling speculative voice. Check an impaired replay with a newer accepted jump.

### XL421 Classic bindings and script operands

Academy SP keeps 300 ms boarding and immediate pilot throws. Academy MP follows G_UpdateClientAnims and CG_SetLerpFrameAnimation for body blending while preserving boarding start ticks. OnSameTeam compares the firing hull with the actual target, including Siege NPCs. Reject cross-instance guidance and keep friendly-fire shove eligibility separate. Check differing pilot and hull teams, late joins, dismounts and passenger poses. RMG collision, YT-1300 attachments and the missing bomb launch and muzzle media remain separate.

### XL422 Controls and contact effects

Both multiplayer CG_CheckPlayerstateEvents paths compare indexed events. JKX JumpCueMP uses a remote EVENT_JUMP without command identity. A cumulative acknowledgement and an absent unreliable event cannot distinguish rejection from packet loss. Networking owns per-command acceptance history. Preserve immediate voice and check an impaired rejected jump followed by a newer accepted jump before reconciling corrections. No protocol change in this group.

### XL426 Arena options and Academy views

Academy SP_worldspawn passes fogstart and radarrange before client spawns. Radar already consumes the override. RangedFogIndex selects only the last global volume for a linear ramp. SingleView keeps the arena override during zoom and uses distanceCull as the endpoint. Campaign zoom takes precedence over linFogStart and a restored fixed start ends at opaque depth. Compare codemp/cgame/cg_view.c 2619 and rd-vanilla/tr_shade.cpp 1574 with code/cgame/cg_view.cpp 2118 and code/rd-vanilla/tr_shade.cpp 1814. Native fog texture coordinates, portal rejection and volumetric exclusion follow the active ramp. Q3VolumeTest covers signed start, texel endpoints and zoom clamping. This resolves the MP source decision. Regenerate affected maps and compare global and local fog on Vulkan before visual signoff.

### XL434 Connection and campaign effects

Classic multiplayer restores the two connect.menu frames and UI_DrawConnectScreen rows at y130, 178, 210 and 306 in RmlUi. The selected server supplies the map and title. Native challenge and connect sends drive the request count, failover resets it and Escape reaches the active abort callback. Stock, unknown servers, pure waits and download progress retain native handling. The Academy master MOTD has no equivalent source here.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Both multiplayer titles use UI_DisplayDownloadInfo rows in connect.rui for active package transfers. Shared server lookup chooses the frame. Only Academy shades it. Filename, per-file percent, copied bytes, rate and remaining time use native download samples and the original 4096-byte and whole-second gates. Escape cancels the transfer through the modal owner. The updater, Stock and unknown title keep the native progress box. No master MOTD is invented.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL436 Classic video and character surfaces

CG_General in CODE-mp and codemp submits the model and specialized state. CG_Mover owns arbitrary secondary brush models. Following XL433 smoke and XL435 warning overlays, Academy corpse shells now use the death-time Force side and shared disintegration frame. Both arenas retain the sequenced weapon event. Academy adds a separate sequenced side event even for unarmed bodies. Verify opaque skin fade, attachment alignment and PVS return.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP WP_SaberPositionUpdate uses sv_fps for held blade lead. Use the sum of absolute velocity components with a normalized direction and a 70-unit cap. Share the projected samples across authoritative and replay paths while keeping visual hilts and thrown sabers independent. Trace against solids before advancing the proxy. The synchronized setting does not set Q4 tick duration. Check a wall, a moving duel and reconciliation at different rates.

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Both arena variants keep original command time with the predicted gait. A fresh PMF_JUMPED on the exact acknowledged tick can recover a missed local jump cue through JumpCueMP. No inference from absent or skipped flags. Test stale, duplicate, respawn and spectator boundaries. Negative correction and independent saber hops remain open.

Academy MP CG_BodyQueueCopy samples local ragdoll state at respawn. Capture the outgoing presentation before replacing the player. Require a matching spawn, life, arena, model, pose and copy time between death and transition. A skipped life or stale owner retains ordinary contact checks. No new snapshot fields. Check both snapshot orders and loss of visibility.

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

For cold remote MP model changes, SetupGameModelMP now borrows a compatible resident appearance and voice while retaining the recipient animator and weapon. Team donors must match side and skin. Outcast alone may reuse a deferred FFA donor. Load directly without a suitable donor. Check cold join, mismatched team skins, scoreboard flush and loaddefered in both titles. No new snapshot fields. The added flight path exits before multiplayer dispatch.

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The network rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### XC11 first-use entity definitions

A matching dedicated server and client on the Academy Jedi overlay reproduced a disconnect in snapshot 1. The client read Luke and Alora, then rejected the class for slot 42. The class guard introduced in 84ff966a27 looked up a declaration without parsing it. A first-use definition could therefore have an empty dictionary when the guard checked spawnclass. The native declaration owner now resolves inheritance before that check. Existing occupants still use their runtime type. Unknown and wrong-slot classes remain rejected before any occupant is recycled. The live snapshot, server demo baseline and saved network state readers use this check. Neither the wire format nor the save layout changed.

The LLVM 23.1.7 multiplayer trust fixture passed with cold actor and player dictionaries, a matching existing occupant, invalid definitions and reversed slots. The fixture also models the typed CVar flags and modification counter used by the current settings code. The Release link and staged DLL matched `b719ed68aeed7cd08f6d640ae0b519de52c380006f059b495a85b31694895ad3`. Repeating the same Vulkan overlay admitted the first and late peers. The log did not identify slot 42 by class name. Server demos and saved network-state playback were reviewed in source only.

### CL7 initial event delivery

Both arenas use [BeginInitialEventMP](../../src/game/jkx/mp/InitialEvent.h "BeginInitialEventMP") for reliable events to a joining client. The event byte, 32-bit spawn ID, event ID, sample time and aligned size field retain the native read order. WriteLong uses 32 bits and WriteData already aligns. The enhancement baseline still precedes drain, including idle samples. Corpse and Academy seat updates retain the live instance broadcast and replay only to the joining viewer. No payload, event number, saved state or recipient changed. See Game_network.cpp, Entity.cpp and 4ab61ac6af, d89ac412b7, 17a2294ef8 and d89c0585ae. CL11 checks late entry with active and expired effects, bodies and occupied seats.

### CL9 Academy NPC replication

NPC replica event and pose policy belongs to Academy arenas. The NPC translation unit still implements the SDK callbacks with their native base calls. Snapshot cycle offsets retain the existing Academy actor and channel predicates. Preserve payload size, field ordering, re-entry and stale cleanup (d6197583c4 and a8acd6c306).

### CL11 baseline envelope and jump replay

[Initial event contract](../../tools/tests/jkx_initial_event_contract.py) exercises the real write operations and replay branches with a recording sink. Join and transfer retain enhancement before drain. The [live runs](jkx-sourcemap-qualification.md#cl11-cleanup-qualification) separately establish jump rejection, replay and sound gating in both arenas. The synthetic body and seat buffers only establish envelope and recipient handling.
