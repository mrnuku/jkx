# Prediction and snapshots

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

JKX appends launch, turn and steering times in milliseconds, rank, return state, world-space origin, velocity and yaw to the MP player state. The two world-space trajectory keys persist through the 300 ms catch cooldown so remote rendering can interpolate missed phases. The server stamps the guard move and contact time once. Clients deduplicate the visual reaction by that time. No separate predicted entity is spawned. Wound cooldown remains server-only. Clients and server must use matching JKX modules. The largest observed baseline in the [flight fixture](jkx-mp-parity.md) was 3324 of 4096 bits. The inherited player payload and campaign saves are unchanged.

The entity appends [`jkxMultiplayerPlayer::WriteToSnapshot`](../../src/game/jkx/mp/Player.cpp#L424) after the SDK payload. [`jkxMultiplayerPlayer::ReadFromSnapshot`](../../src/game/jkx/mp/Player.cpp#L460) restores deadlines before [`jkxMultiplayerPlayer::BeginMove`](../../src/game/jkx/mp/Player.cpp#L1060) replays local movement. [`jkxMultiplayerPlayer::PredictImpulse`](../../src/game/jkx/mp/Player.cpp#L1491) records reliable input and [`jkxMultiplayerPlayer::RunHeldPowers`](../../src/game/jkx/mp/Player.cpp#L2351) handles button state.

## JKX network player

jkxMultiplayerPlayer appends its own typed state after idPlayer serialization. SpawnToPoint resets the life and command baseline. The initial extension uses 138 payload bits before delta overhead. Release compilation passed. The later [network player](../../src/game/jkx/mp/Player.cpp) includes resources, deadlines and held saber state. The largest full entity baseline observed with the local player payload was 2602 bits out of 4096 including the last non-duplicated command timestamp. The client uses that timestamp for native inventory, custom reserve and firing deadline reconciliation. This is measured before packet delta compression.

## Multiplayer prediction ownership

CG_PredictPlayerState (JK2MP cg_predict.c:568, Academy cg_predict.c:927) replays commands after authoritative player state. Q4 AsyncClient already runs both catch-up and snapshot-only replay. Restore extra state with the network entity before LocalClientPredictionThink. Academy also predicts vehicle movement (cg_predict.c:1370), requiring separate owner, mount and dismount reconciliation.

Compare the player command replay in CG_PredictPlayerState with Q4 client prediction. Preserve Q4 snapshot encoding and server authority. See [loopback results](jkx-mp-parity.md) for tested costs, strike timing and unresolved actions.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [network.command-events](jkx-parity.md#networkcommand-events) | — | Q4+JKX | — | Unresolved |
| [network.command-phases](jkx-parity.md#networkcommand-phases) | — | JKX | — | Unresolved |
| [network.command-replay](jkx-parity.md#networkcommand-replay) | — | replay Q4, triggers Unresolved, recoil JKX | — | Unresolved |
| [network.command-rng](jkx-parity.md#networkcommand-rng) | — | JKX | — | Unresolved |
| [network.integrate](jkx-parity.md#networkintegrate) | — | Q4 | — | Unresolved |
| [network.rejoin](jkx-parity.md#networkrejoin) | — | JKX | — | Unresolved |
| [network.remote-pose](jkx-parity.md#networkremote-pose) | — | Q4 | — | Unresolved |
| [network.snapshot](jkx-parity.md#networksnapshot) | — | Q4+JKX | — | Unresolved |
| [network.solids](jkx-parity.md#networksolids) | — | Q4 | — | Unresolved |
| [network.vehicle-replay](jkx-parity.md#networkvehicle-replay) | — | — | — | Missing |

### Mixed decisions

- `network.snapshot` JK2MP · intentional — Q4 restores native player fields. JKX reconciles additional command state.
- `network.command-events` JK2MP · intentional — Q4 processes native entity events. JKX handles additional events such as sentry explosions.

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

- `network.vehicle-replay` JK3MP · Expected Q4+JKX — Academy selects cg_vehPmove while piloting. JKX would select the predicted owner within Q4 command replay.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `CG_BuildSolidList` | [cg_predict.cpp L46](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L46) | [cg_predict.c L26](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L26) | [cg_predict.cpp L49](../../references/OpenJK/code/cgame/cg_predict.cpp#L49) | [cg_predict.c L67](../../references/OpenJK/codemp/cgame/cg_predict.c#L67) | - | different tokens |
| `CG_ClipMoveToEntities` | [cg_predict.cpp L79](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L79) | [cg_predict.c L65](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L65) | [cg_predict.cpp L107](../../references/OpenJK/code/cgame/cg_predict.cpp#L107) | [cg_predict.c L232](../../references/OpenJK/codemp/cgame/cg_predict.c#L232) | - | different tokens |
| `CG_InterpolatePlayerState` | [cg_predict.cpp L325](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L325) | [cg_predict.c L189](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L189) | [cg_predict.cpp L366](../../references/OpenJK/code/cgame/cg_predict.cpp#L366) | [cg_predict.c L449](../../references/OpenJK/codemp/cgame/cg_predict.c#L449) | - | different tokens |
| `CG_PointContents` | [cg_predict.cpp L168](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L168) | [cg_predict.c L147](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L147) | [cg_predict.cpp L200](../../references/OpenJK/code/cgame/cg_predict.cpp#L200), [cg_predict.cpp L204](../../references/OpenJK/code/cgame/cg_predict.cpp#L204) | [cg_predict.c L407](../../references/OpenJK/codemp/cgame/cg_predict.c#L407) | - | ambiguous |
| `CG_PredictPlayerState` | [cg_predict.cpp L599](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L599) | [cg_predict.c L568](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L568) | [cg_predict.cpp L640](../../references/OpenJK/code/cgame/cg_predict.cpp#L640) | [cg_predict.c L927](../../references/OpenJK/codemp/cgame/cg_predict.c#L927) | - | different tokens |
| `CG_ProcessSnapshots` | [cg_snapshot.cpp L340](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L340) | [cg_snapshot.c L315](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L315) | [cg_snapshot.cpp L336](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L336) | [cg_snapshot.c L366](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L366) | - | different tokens |
| `CG_ReadNextSnapshot` | [cg_snapshot.cpp L238](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L238) | [cg_snapshot.c L247](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L247) | [cg_snapshot.cpp L245](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L245) | [cg_snapshot.c L291](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L291) | - | different tokens |
| `CG_ResetEntity` | [cg_snapshot.cpp L33](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L33) | [cg_snapshot.c L15](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L15) | [cg_snapshot.cpp L35](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L35) | [cg_snapshot.c L36](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L36) | - | different tokens |
| `CG_SetInitialSnapshot` | [cg_snapshot.cpp L80](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L80) | [cg_snapshot.c L66](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L66) | [cg_snapshot.cpp L87](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L87) | [cg_snapshot.c L101](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L101) | - | different tokens |
| `CG_SetNextSnap` | [cg_snapshot.cpp L205](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L205) | [cg_snapshot.c L185](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L185) | [cg_snapshot.cpp L212](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L212) | [cg_snapshot.c L227](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L227) | - | different tokens |
| `CG_TouchItem` | [cg_predict.cpp L468](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L468) | [cg_predict.c L246](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L246) | [cg_predict.cpp L509](../../references/OpenJK/code/cgame/cg_predict.cpp#L509) | [cg_predict.c L558](../../references/OpenJK/codemp/cgame/cg_predict.c#L558) | - | different tokens |
| `CG_TouchTriggerPrediction` | [cg_predict.cpp L514](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L514) | [cg_predict.c L367](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L367) | [cg_predict.cpp L555](../../references/OpenJK/code/cgame/cg_predict.cpp#L555) | [cg_predict.c L685](../../references/OpenJK/codemp/cgame/cg_predict.c#L685) | - | different tokens |
| `CG_Trace` | [cg_predict.cpp L151](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp#L151) | [cg_predict.c L130](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_predict.c#L130) | [cg_predict.cpp L179](../../references/OpenJK/code/cgame/cg_predict.cpp#L179) | [cg_predict.c L373](../../references/OpenJK/codemp/cgame/cg_predict.c#L373) | - | different tokens |
| `CG_TransitionEntity` | [cg_snapshot.cpp L54](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L54) | [cg_snapshot.c L38](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L38) | [cg_snapshot.cpp L56](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L56) | [cg_snapshot.c L73](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L73) | - | different tokens |
| `CG_TransitionSnapshot` | [cg_snapshot.cpp L119](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp#L119) | [cg_snapshot.c L113](../../.tmp/references/Jedi-Outcast/CODE-mp/cgame/cg_snapshot.c#L113) | [cg_snapshot.cpp L126](../../references/OpenJK/code/cgame/cg_snapshot.cpp#L126) | [cg_snapshot.c L154](../../references/OpenJK/codemp/cgame/cg_snapshot.c#L154) | - | different tokens |
| `ClientCommand` | [g_cmds.cpp L1011](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L1011) | [g_cmds.c L2158](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L2158) | [g_cmds.cpp L1368](../../references/OpenJK/code/game/g_cmds.cpp#L1368) | [g_cmds.c L3435](../../references/OpenJK/codemp/game/g_cmds.c#L3435) | - | ambiguous |
| `ClientNumberFromString` | [g_cmds.cpp L127](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L127) | [g_cmds.c L180](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L180) | [g_cmds.cpp L128](../../references/OpenJK/code/game/g_cmds.cpp#L128) | [g_cmds.c L184](../../references/OpenJK/codemp/game/g_cmds.c#L184) | - | different tokens |
| `Cmd_Give_f` | [g_cmds.cpp L295](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L295) | [g_cmds.c L225](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L225) | [g_cmds.cpp L274](../../references/OpenJK/code/game/g_cmds.cpp#L274) | [g_cmds.c L352](../../references/OpenJK/codemp/game/g_cmds.c#L352) | [SysCmds.cpp L1329](../../src/game/gamesys/SysCmds.cpp#L1329) | different tokens |
| `Cmd_God_f` | [g_cmds.cpp L445](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L445) | [g_cmds.c L365](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L365) | [g_cmds.cpp L424](../../references/OpenJK/code/game/g_cmds.cpp#L424) | [g_cmds.c L404](../../references/OpenJK/codemp/game/g_cmds.c#L404) | [SysCmds.cpp L1371](../../src/game/gamesys/SysCmds.cpp#L1371) | different tokens |
| `Cmd_Kill_f` | [g_cmds.cpp L588](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L588) | [g_cmds.c L496](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L496) | [g_cmds.cpp L567](../../references/OpenJK/code/game/g_cmds.cpp#L567) | [g_cmds.c L536](../../references/OpenJK/codemp/game/g_cmds.c#L536) | [SysCmds.cpp L1480](../../src/game/gamesys/SysCmds.cpp#L1480) | different tokens |
| `Cmd_LevelShot_f` | [g_cmds.cpp L574](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L574) | [g_cmds.c L444](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L444) | [g_cmds.cpp L553](../../references/OpenJK/code/game/g_cmds.cpp#L553) | [g_cmds.c L469](../../references/OpenJK/codemp/game/g_cmds.c#L469) | - | different tokens |
| `Cmd_Noclip_f` | [g_cmds.cpp L546](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L546) | [g_cmds.c L416](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L416) | [g_cmds.cpp L525](../../references/OpenJK/code/game/g_cmds.cpp#L525) | [g_cmds.c L446](../../references/OpenJK/codemp/game/g_cmds.c#L446) | [SysCmds.cpp L1456](../../src/game/gamesys/SysCmds.cpp#L1456) | different tokens |
| `Cmd_Notarget_f` | [g_cmds.cpp L522](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L522) | [g_cmds.c L392](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L392) | [g_cmds.cpp L501](../../references/OpenJK/code/game/g_cmds.cpp#L501) | [g_cmds.c L426](../../references/OpenJK/codemp/game/g_cmds.c#L426) | [SysCmds.cpp L1429](../../src/game/gamesys/SysCmds.cpp#L1429) | different tokens |
| `Cmd_SetViewpos_f` | [g_cmds.cpp L692](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L692) | [g_cmds.c L1734](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L1734) | [g_cmds.cpp L671](../../references/OpenJK/code/game/g_cmds.cpp#L671) | [g_cmds.c L2502](../../references/OpenJK/codemp/game/g_cmds.c#L2502) | [SysCmds.cpp L2342](../../src/game/gamesys/SysCmds.cpp#L2342) | different tokens |
| `Cmd_Where_f` | [g_cmds.cpp L604](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L604) | [g_cmds.c L1375](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L1375) | [g_cmds.cpp L583](../../references/OpenJK/code/game/g_cmds.cpp#L583) | [g_cmds.c L1845](../../references/OpenJK/codemp/game/g_cmds.c#L1845) | - | different tokens |
| `ConcatArgs` | [g_cmds.cpp L69](../../references/OpenJK/codeJK2/game/g_cmds.cpp#L69) | [g_cmds.c L122](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_cmds.c#L122) | [g_cmds.cpp L70](../../references/OpenJK/code/game/g_cmds.cpp#L70) | [g_cmds.c L129](../../references/OpenJK/codemp/game/g_cmds.c#L129) | - | different tokens |
| `ConsoleCommand` | [g_svcmds.cpp L628](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L628) | [g_svcmds.c L398](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_svcmds.c#L398) | [g_svcmds.cpp L963](../../references/OpenJK/code/game/g_svcmds.cpp#L963) | [g_svcmds.c L502](../../references/OpenJK/codemp/game/g_svcmds.c#L502) | - | different tokens |
| `Svcmd_EntityList_f` | [g_svcmds.cpp L41](../../references/OpenJK/codeJK2/game/g_svcmds.cpp#L41) | [g_svcmds.c L271](../../.tmp/references/Jedi-Outcast/CODE-mp/game/g_svcmds.c#L271) | [g_svcmds.cpp L64](../../references/OpenJK/code/game/g_svcmds.cpp#L64) | [g_svcmds.c L307](../../references/OpenJK/codemp/game/g_svcmds.c#L307) | - | different tokens |
