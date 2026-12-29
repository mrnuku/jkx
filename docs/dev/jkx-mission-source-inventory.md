# Outcast and JKX mission scripting, cinematics and camera crosswalk

## XC2 shared prerequisites

Raven 85f58467 and d71d53e8 WPTable accept the emplacement and both AT-ST banks. Both campaign receivers refill the reserve before checking weapon locks. Only an unlocked legacy driver can request a bank change. Keep the active barrel, switch deadline and exit loadout with the vehicle. Check live orders before boarding, while locked, during a bank switch and after dismount. Academy MP Q3_SetInvisible clears contents but reveal only clears EF_NODRAW. The server still owns Q3_SetSolid retries. Three snapshot bits carry the two decisions separately. Test overlap, reveal, accepted retry, late join and instance transfer with two clients.

## XC1 closure checks

Both campaign grants need separate checks for walker and emplaced identities. Late USE and DELAYED callbacks share the saved program ordering prerequisite. Keep remote solidity retry separate from visibility. See the [decision register](jkx-sourcemap-qualification.md#xc1-decision-register).

## XC0 dependency review

Reopened both campaign weapon grants and Academy MP remote solidity. Late ICARUS registration now uses the [native program library](#pk3-native-program-library) and saved program order. See [XC0 review](jkx-sourcemap-qualification.md#xc0-review).

## Campaign dependency discovery

Both SP games bind behavior slots to the receiving actor. Academy's
`SP_NPC_Jedi` prioritizes random students, then master and trainer flags.
`SP_NPC_Tavion_New` checks scepter equipment before the other variants.
The [cast resolver](../../src/tools/q3converter/Q3AcademyCast.inl) reads
the scene animation bank and actor flags for both BSP and model publication.
Shared student meshes keep their retail family order. A cast containing
both Tavion appearances gets a separate scepter definition. The job
prefixes preserve existing asset paths. The ceremony skin and animation
decisions supersede the fixed lists in `bd5972a3a` and the rule inputs
in `be01319ce`. Rechecked the changed signatures of CeremonyCast,
HumanoidSteps and BindAnimationSounds. The latter two still translate
footstep sides, reverse frame numbers and validate event bounds for shared
humanoid media. The Academy scene bank supplies its own optional events.

The shared SP linker binds cinematic spawn scripts on the original
receiver. Academy students now use the same path as other actor slots.
ReadAcademyActor still checks for the presence of nodelay and uses flag
32 for Howler profiles. PublishSceneGraph exports waypoints for Outcast
campaigns and Academy arenas. Academy SP still uses markers for NPC
navigation. Its sight grid is independent of the waypoint decision.
CampaignMovieDuration retains both titles' timing checks and lets the
Academy caller publish each selected movie during the same read.

Revision 165 records the source review for 4e3385ad7 and 41e361e67.
The staged Release converter linked nine Yavin1 student spawns to four
programs and found the three intro films plus ja03 across the two Yavin
scripts. Cast, students, ceremony and followup export completed in an
isolated profile. The missing optional scripts/yavin1/spawn_silent.ibi
still emits a warning. Pit changed only its player binding to player_kyle.
Pit2 reproduced the staged map byte for byte, including its custom duel
and lighting. The map-list and shared music suites passed 12 checks.
These are conversion checks. Live campaign playback remains unverified.

Revision 166 follows the new CampaignMovieDuration signature through
ExportJK2Crawl. The Outcast timing path still uses default publication.
ExportRunnerSoundSet gains an idList dependency in the resolver with
unchanged stage selection. As of 50c625a9d, the Imperial equipment job
retains NPC rank and loadout decisions while the player Bryar job owns
its world model and primary fire sound independently.

## SP callback ownership

Both Raven SP sequencers dispatch AFFECT on the receiver. In
`rotate_dish`, the parent enables the camera and dispatches a FLUSH at
byte 798. Each of the four mover branches issues its own CAMERA DISABLE.
Keep the trigger's target for normal use dispatch, including receivers
that appear later. Both SP versions of `G_UseTargets2` tolerate an empty
target group. Multiplayer retains its existing diagnostic.

The coolant switch removes the hurt and effect entities. It never stops
the other runner. Both versions of `GEntity_UseFunc` guard activation
with SVF_INACTIVE while `G_RunThink` continues tasks already in flight.
Keep the owner check after waits and resolve each USE against live targets.

In both SP versions of `Q3_Interface.cpp`, leader assignment, animation
hold times, enemy scanning and ignoring enemies are independent. In
`check_bigdoor`, Jan drops her leader before a scripted navgoal. Idle
default behavior has no escort destination and still permits visual
acquisition. In `need_jan`, releasing the pose leaves the prior ignore
order intact until an explicit change. The SP default enemy check drops
an ignored opponent. See `NPC_BSDefault` and `NPC_CheckEnemy`.
These rules leave the Academy and Outcast scripts in control of their
own changes. No change to MP script orders is intended.

Verification for 32b138b68 and 18e30bbaa used the Release BSP fixtures
and hidden Vulkan scene-script exports. Kejim Post emitted one queued
radar mover callback with four branch-local camera releases. The wait
callback has no synthetic hold and the rescue pose release goes straight
to the authored yaw change. Kejim Base retained the alternating timed
USE sequence with no shutdown wrapper. Yavin1b exported 391,416 bytes.
Those exports verified translation only.

Follow-up with `tools/tests/jkx_kejim_callbacks.py` used the loose Post
and Base maps under `.install`, hidden Vulkan and a muted isolated SP
profile. The checks invoke the converted callbacks in a live map.
They do not traverse the missions from start to finish.

- Post runner 338 put Jan in `bs_default` with the leader release flag set.
  Runner 301 released a controlled console pose and crouched Jan while
  preserving ignore-enemies. Rescue cleared crouch. Only the subsequent
  explicit combat order cleared ignore-enemies.
- The first dish rotation advanced the angle variable from 0 to 1.
  Two camera samples matched the radar marker. The third returned to
  the player. The remaining three branches have translation evidence only.
- Base remains a development map with a leak. An isolated `dmap savePath
  noFlood noAAS` build allowed the callback check. Runner 557 removed
  hurt trigger 133 and steam emitter 545. Runner 1563 continued to wait
  and logged empty coolant lookups at both byte offsets 118 and 50.
  The test did not measure player damage or qualify navigation and lighting.

The existing deferred shake1 callback and unsupported commander remain.

## Outcast runner extraction

At 64dfe4182 and d10b3d96d the scene pass retains source order, the shared
reference budget and the post-pass sequence of group checks, exit linking,
actor behavior binding and world spawn registration. Only STEP_NEXT allows
another reader to examine the same source. STEP_DONE includes deliberately
deferred actors and callbacks. STEP_ERROR aborts the export.

Three JK2SP inputs complement the existing runtime decisions.

- `campaignReader_t::ReadTrigger` supplies the touch audience, facing and
  use restrictions consumed by the Touch_Multi path.
- `campaignReader_t::ReadRelay` admits a named autosave with no forwarding
  target, delay, wait or flags. The gameplay relay requests the checkpoint.
- `campaignReader_t::ReadCallbackSkip` links the literal skip handler or
  defers the owner if the handler cannot be translated. Runtime registration,
  clearing and invocation remain separate.

These describe JKX admission limits, not additional retail requirements.
Academy and both arena variants bypass the Outcast reader. Neither traversal
nor export buffer management is a gameplay target.

The Release client and native BSP fixtures passed. Hidden Vulkan scene-script
exports matched the preceding staged scripts byte for byte on Kejim Post
(1,725,591 bytes) and Kejim Base (1,899,571 bytes). The existing Post
commander and shake1 gaps remain. No geometry, bake or live encounter was
requalified.

## Converter decision boundaries

The JKX gameplay register tracks conversion when an authored choice changes
what a player, NPC or script can do. Keep the specific binder or branch
beside its consumer. Exclude traversal, file output, geometry, material and
lighting machinery from gameplay fingerprints. Use the native BSP fixtures
for export mechanics. A field in an exported map alone cannot prove runtime
behavior.

The Outcast pass reads squad roles, droid variants, station capacity and
triggered brushes in individual readers. Academy splits SP actor selection
from arena pain callbacks, hurt toggles and Siege receivers. Both retain
source entity order, shared work limits and the original early exits.
WriteMap dispatches the world, runners and starts in their original order.
The register selects the checkpoint, radar, remap, team and breakable
branches individually. The droid structure binding now distinguishes four
readers. The former death-target subrange is part of the squad reader and
does not independently decide equipment.

The Release client and native BSP fixture built successfully. Staged
scene-script output matched the pre-extraction bytes for Kejim Post,
Kejim Base, Yavin1, Yavin1b and Academy1. This verifies script export only.
No map, lighting, multiplayer match or live encounter was requalified.

## Authored encounter activation

Both SP versions of `NPC_Spawn` in OpenJK's `codeJK2/game/NPC_spawn.cpp`
and `code/game/NPC_spawn.cpp` distinguish the spawner's targetname from
the spawned actor's NPC_targetname. The final successful spawn fires target
and gives that actor closetarget in preference to NPC_target on death.
An unlimited count (-1) never reaches either final-use branch. JKX keeps
this distinction in the SP spawner and passes sparse parm1 through parm16
as source strings. The native BSP fixture checks the final links, count and
missing parameter slots. In-game timing and death dispatch remain unverified.
Neither MP variant uses these campaign orders.

The native IBI reader selects a literal AFFECT by receiver and INSERT or
FLUSH mode. Multiple matches are ambiguous. A focused fixture resolves
hall2b case-insensitively and rejects a different mode and an absent name.
This check concerns binding only. ICARUS still owns execution order.

The JK2 scene exporter indexes authored targets, follows literal USE, KILL,
REMOVE, AFFECT and camera references, and checks static receivers for the
walkway trail. Runtime aliases can remain unresolved. The skip dependency
reader ignores a literal NULL reset. Triggered squads use NPC fields, flags
and target links, including the former alarm, generator and death-counter
branches. Mouse spawners distinguish a single use from a repeating death
link. Academy actor export resolves supported roles from NPC class, flags
and available scene libraries in both the runner and model paths.

Release scene-script exports from the staged converter using the retail BSP
filenames produced 109 squad actors on Kejim Post and 58 on Base. The
15 actors newly counted as squads on Post were previously counted in the
runner total. Post still defers shake1 (opcode 19) and lacks the commander
profile at entity 291. Base has zero deferred script runners but still
reports unsupported mover fields. Yavin1, Yavin1b and Academy1 exported
scripts. Yavin1 still references missing spawn_silent for actors 194 and
195. These are converter checks only. They do not establish encounter
completion or change the MP coverage.

## Native behavior registration and recursive linking

Both SP g_spawn tables map the same 15 keys to BSET slots. In OpenJK
`code/game/Q3_Interface.cpp`, registration skips behavior orders and keeps
precaching independent slots if a root is absent. See also the JK2
`g_nav.cpp` blocked handler and both `g_combat.cpp` death dispatchers.
The original RUN linker in JKX `5a0eaa0ce` and the guard adapter in
`9ab79d270` preceded this consolidation.

- The native linker follows literal RUN and SET behavior dependencies
  recursively. RUN invokes its callee now. A SET replaces a later callback,
  including a switch back to an existing handler. Its root can FLUSH a
  previous sequence. An immediate child cannot unwind a caller this way.
  Missing nested programs and synchronous cycles fail the translation.
  Dynamic script names still need runtime resolution.
- The JK3MP arena allowlist still gates each reachable program. JK2MP
  has no SP consumer. This does not grant either MP variant campaign behavior.
- Qualification used the native RBSP fixtures, including mixed SET and RUN
  paths, callback clearing, a missing dependency and deferred FLUSH. No
  live mission or gameplay credit is inferred from conversion.

### Spawner and actor dispatch

The SP cinematic spawner forwards authored slots to each spawned actor.
Outcast checks a blocking actor once per continuous contact after the
speech debounce. Academy registers the slot but its navigation path
does not dispatch it. Both SP death paths additionally dispatch friendly
death for a lethal allied player hit below zero health. These decisions
use existing movement and damage state. Live contact and death checks
remain pending.

### Actor bindings and scene evidence

`BindActorBehaviors` reads callback fields from accepted source actors,
shares translations by slot and canonical source path within a campaign
export and preserves the receiver on invocation. The shared emitter
distinguishes direct actor initialization from a spawner's callback.
Only the supplied external cinematic library bypasses local spawn linking.

The staged Vulkan worker wrote scripts for Kejim Post, Kejim Base, Yavin1,
Yavin1b and Academy1 in the isolated converter profile. Post entity 141
now links the deferred `attack_kyle` FLUSH. Entity 1695 still reports the
existing `shake1` AFFECT limitation. Yavin1b actors 194 and 195 reference
`scripts/yavin1/spawn_silent.ibi`, absent from the installed Academy PK3s.
The loader warns and leaves those slots empty. The unrelated Kor1 member
does not satisfy that reference. This was script export only, without
replacing the interactive maps or verifying the linked Post exit.

## L5 script playback

JK2SP, JK3SP and JK3MP read the same upper and lower deadlines, including
the legacy lower fallback and the infinite hold. JK2MP bypasses that path.
[Player dispatch](../../src/game/jkx/script/PlayerDispatch.inl) keeps actor
fields and animation requests with idPlayer. NPC and player requests check
server authority, JK3MP world and Academy actor before assigning arena tasks.
Campaign commands still own the item and weapon overrides. The paired pose
and scepter protection checks remain JK3SP decisions.

The [arena playback](../../src/game/jkx/jk3mp/script/ScriptPlayback.h) and
[player events](../../src/game/jkx/jk3mp/script/PlayerAnimation.inl) retain
the life identifier and two channel triples. Keep task replacement separate
from timer expiry, and reject stale lives during replay. See `fe7618950`,
`ab9ba47e2` and `4535694ba`.

Source baseline is JKX `c85e45553` and Outcast single-player OpenJK `260c59c2`. Retail runs IBI instructions through a sequencer and task manager. JKX translates supported instructions to native Q4 script at conversion time. At runtime a runner calls the generated function, an SDK thread owns its execution, and entities perform the requested operations. A matching event name alone does not establish equivalent behavior.

## Shared SP objective state and death

The JK2 and JK3 SP releases both issue SHOW followed by PENDING. [SetObjective](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective") combines them, so showing a completed objective makes it pending again. Hide only clears visibility. OpenJK retains the pending-on-death loop in both titles. Its save APIs differ from the original OBJT chunk operations. JKX stores the flags in the entity dictionary and rebuilds the visible lists on restore.

Both player death paths call OBJ_SetPendingObjectives. The JKX death path had no corresponding update. [SetPendingObjectives](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetPendingObjectives") now visits declared mission slots after the duplicate-death guard. Only visible pending slots become failed. This bypasses script notifications and preserves hidden or completed slots. Campaign metadata shares the obj_ prefix and must not be interpreted as a slot.

Academy’s explicit LIGHTSIDE_OBJ failure also calls G_CheckPlayerDarkSide in retail. Recording obj_alignment alone does not establish team or optional saber color changes. These side effects remain open. No new save round trip is claimed.

The staged Yavin1b regression on 2026-12-16 reached TITLE_PLAYER_DEAD before the fix and failed its objective assertion. With the Release module (SHA-256 prefix f34dba01e), the same commands reached TITLE_DEATH_OBJECTIVES_OK. The visible pending slot failed, the completed and hidden slots retained their values, and initialization and alignment metadata survived. The native combat policy fixture checks all six visibility/status combinations. Outcast uses the same handler but was not separately killed in this test.

## Shared SP brush and frame decisions

Source review on 2026-12-16 traces both SP releases through [FormatBrushSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatBrushSet") and the registered entity events. The five retail setter bodies are unchanged from the individual Raven releases through their OpenJK imports to `260c59c2`. Cross-title differences in diagnostic calls do not change these decisions.

**Solidity and visibility.** Both games retry solidification if a body would be trapped. JKX waits on a zero result from [Event_TrySolid](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_TrySolid"), checks the owner after each frame and sets body contents and the clip bit on success. A negative result aborts. Hiding clears contents. Revealing preserves the current contents and does not undo a separate nonsolid command. [Event_MakeNonSolid](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_MakeNonSolid") chooses zero when hidden or corpse contents when visible. Both releases also clear the body bit from the clip mask for NPCs without SFB_NOTSOLID. The event used to leave that bit intact. It now applies [NonSolidClipMask](../../src/game/jkx/sp/script/ActorPolicy.h "NonSolidClipMask") for both titles. The combat policy test checks ordinary and cinematic NPCs, flag 64, unrelated mask bits and non-NPCs. The overlap query is a native bounds check. Both pinned releases and OpenJK's SolidifyOwner distinguish a delayed success from the first request. The translator now emits [Event_RetrySolid](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_RetrySolid") after waiting and rechecking the owner. Immediate success sets BODY unconditionally. Delayed success adds it only on an NPC without flag 64, leaving other masks intact. The script thread resumes on success in place of completing TID_RESIZE. Previously translated scripts need regeneration to make this distinction.

The Release Q3 BSP fixture checked the emitted retry and the combat-policy fixture checked the mask matrix. On 2026-12-16 the mixed-title Yavin1b fixture reached TITLE_SOLID_OK with module SHA-256 prefix 477ba3d1c. It exercised an occupied initial attempt, an occupied retry and both success paths. It did not measure the mask bits in the live session.

For a staged, self-contained Academy scene, run `python tools/build/convert_yavin.py refresh-script --map yavin1b --q4 <Q4-root> --academy <GameData/base>`. This uses native `scene-script` with the original BSP and checks the existing map, entity inventory and script hashes before publishing. The Yavin opening still requires the separate actor links in its full refresh. Yavin1b resolved 32 map callbacks, emitted three retry sites, and passed the mixed-title fixture again after publication. No geometry, AAS or lighting refresh was needed.

**Model frames.** Three setters converge on [Event_SetBrushFrame](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_SetBrushFrame"). Mode 3 writes start and current, mode 2 changes only end, and mode 0 tests the upper bound first. This order matters for inverted intervals. Requests below start otherwise leave the current frame alone. Shader controls use channel 9. Native model frames use the MD3 channel and replace the pending 50 ms update. The comparison covers supported converted non-client models and shader controls within their valid frame ranges. JKX rejects invalid frame dependencies and out-of-range authored endpoints. No new switch or timing playback test was run.

## Shared SP actor setter review

Rechecked the fall, knockback and undying branches after adding [Academy direct firing](jkx-npc-source-inventory.md#sp-cinematic-orders). Their enclosing setter changed, but the new field matches none of those inputs and leaves their consumers intact.

The 2026-12-16 review compares JK2 `85f5846` and JK3 `d71d53e` with both OpenJK imports and clean `260c59c2`. The four Q3 setters retain their decisions across those revisions. Diagnostic APIs differ between titles. This review concerns campaign actors, with no MP assignment or fresh playback.

- **Actor stats.** The [NPC dispatch](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetActor") accepts integer aggression 1 through 5 without clamping rejected values. The Jedi controller consumes that value. Undying is independent of invincibility. The NPC and [player paths](../../src/game/jkx/script/PlayerDispatch.inl "idPlayer::Event_SetActor") retain the flag across hits. [ScriptSurvives](../../src/game/jkx/sp/script/ActorPolicy.h "ScriptSurvives") requires a previously living actor, a lethal result and no bypass. [CheckScriptDeath](../../src/game/Actor.cpp "CheckScriptDeath") restores one health before running an available death callback. Rosh’s linked intervention occurs earlier. The setter review does not certify that encounter’s callback timing.
- **Movement flags.** The NPC-only fall flag is read before fatal tumble anticipation in AI.cpp. Already committed falls and damage are separate decisions. Knockback can also be set on the player. When the scripted jump owns the native flag, the NPC setter changes the saved restoration value. The jump cleanup consumes and deletes that value. This matches the authored flag intent and leaves actual impulse-path coverage open.

## Shared SP signal and cinematic skip review

Comparing Raven JK2 `85f5846` and JK3 `d71d53e` with the first OpenJK imports and clean `260c59c2` on 2026-12-16 found no body changes within each title’s three registered source functions.

### Signal ownership

Both task managers publish before completing the task and consume only when a named signal exists. Repeated publication overwrites a single entry. Outcast uses its owning ICARUS instance and Academy passes the interface explicitly. Both use case-sensitive string keys. The [translator](../../src/tools/q3converter/Q3Icarus.cpp "WriteIcarusBody") emits a publish call or a frame wait loop. The [shared event](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_ScriptSignal") converts name bytes to hex so the world dictionary preserves case distinctions. A miss returns zero without deleting anything. Success removes the entry before returning one.

The two mapped branches share one event. The save path is a native equivalent for the stored latch. Both retail instances serialize their signals. JKX serializes the world entity’s spawn arguments in [Save](../../src/game/Entity.cpp "idEntity::Save") and [Restore](../../src/game/Entity.cpp "idEntity::Restore"). This source finding covers supported literal names. It does not qualify the pending-across-save runtime case.

### Skip registration

Both retail setters clear on either `none` or `NULL` without regard to case. Both `g_active.cpp` consumers run the named callback once and clear the binding. Buffer sizes and the run-script interface differ. JKX [formats the SET](../../src/tools/q3converter/Q3Icarus.cpp "FormatCinematicSkip"), dispatches through the thread event and registers one scoped runner. [SkipCinematic](../../src/game/Game_local.cpp "idGameLocal::SkipCinematic") clears ownership before cancellation and callback execution.

**Partial in both titles.** Literal dependency discovery ignores both clear tokens, but the formatter converts only `null` to an empty name. It canonicalizes `none` to `scripts/none.ibi`. In the absence of that runner registration fails, the generated script returns early and the previous callback can remain set. Existing successful authored skip tests do not establish this case.

## Function crosswalk

Each row follows one responsibility from the retail owner through the corresponding JKX entry and its consumers. The relationships below describe source behavior. The [single-player evidence](jkx-sp-sourcemap.md) records gameplay observations separately.

| ID | Responsibility | Outcast SP | JKX converter and runtime | Relationship |
|---|---|---|---|---|
| M01 | Load and execute a script | [`ICARUS_RunScript`](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp#L90), [`CSequencer::Run`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L330) | [`icarusView_t::Open`](../../src/tools/q3converter/Q3Icarus.cpp "icarusView_t::Open"), [`WriteIcarusScriptWithRuns`](../../src/tools/q3converter/Q3Icarus.cpp "WriteIcarusScriptWithRuns"), [`RunTargetScript`](../../src/game/Target.cpp "RunTargetScript") | Split across conversion and runtime. Literal RUN dependencies must translate before publishing the script. The runtime starts a compiled function. |
| M02 | Schedule a runner | [`target_scriptrunner_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L799), [`scriptrunner_run`](../../references/OpenJK/codeJK2/game/g_target.cpp#L724) | [`jkxScriptRunner::Event_Use`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Use"), [`jkxScriptRunner::Event_Run`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Run"), [`FindTargetScript`](../../src/game/Target.cpp "FindTargetScript") | Native delayed event retains the activator. Count, cooldown and callback selection are checked separately. Spawn policy chooses the runner or activator as callback owner. |
| M03 | Relay and counter | [`target_relay_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L426), [`target_counter_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L581) | [`jkxRelay::Event_Activate`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Event_Activate"), [`jkxRelay::Event_UseGo`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Event_UseGo"), [`idEntity::ActivateNamedTargets`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::ActivateNamedTargets") | Converted keys select intermediate and final targets. Native activation preserves the activator across the relay. |
| M04 | Spawn and bind actor callbacks | [`NPC_Spawn_Go`](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp#L1150), [`G_ActivateBehavior`](../../references/OpenJK/codeJK2/game/NPC_utils.cpp#L871) | [`jkxCinematicSpawner::Event_Activate`](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Event_Activate"), [`StartActorCallback`](../../src/game/ai/AI.cpp "StartActorCallback"), [`RunTargetScript`](../../src/game/Target.cpp "RunTargetScript") | The spawner copies authored aliases and parameters, creates the AI and starts its initial function. Later use, anger, pain and death callbacks belong to the live actor. |
| M05 | USE versus AFFECT | [`Q3_Use`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4247), [`CSequencer::Affect`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2128) | [`idEntity::Event_UseNamedTarget`](../../src/game/jkx/common/script/TargetEvents.inl "idEntity::Event_UseNamedTarget"), [`idEntity::ActivateNamedTargets`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::ActivateNamedTargets"), [`FindAffectReceiver`](../../src/game/jkx/common/script/AffectEvents.inl "FindAffectReceiver"), [`Affect`](../../src/game/jkx/common/script/AffectEvents.inl "Affect") | USE fans out to ordinary target names. AFFECT resolves a script alias to one receiver and starts a function on that actor. |
| M06 | INSERT and FLUSH | [`CSequencer::Affect`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2128), [`CSequencer::Flush`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L128) | [`idEntity::Event_InsertAffect`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_InsertAffect"), [`idEntity::Event_Affect`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_Affect"), [`idThread::SetActorOwner`](../../src/game/script/Script_Thread.cpp "idThread::SetActorOwner"), [`idThread::FlushActorCallbacks`](../../src/game/script/Script_Thread.cpp "idThread::FlushActorCallbacks"), [`idThread::Execute`](../../src/game/script/Script_Thread.cpp "idThread::Execute") | INSERT suspends a prior thread for the same spawn ID. Replacement cancels affected work, including scoped mover playback. The executing thread checks interruption before advancing. |
| M07 | Wait and completion | [`CTaskManager::Wait`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1079), [`CTaskManager::Completed`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L929), [`Q3_TaskIDComplete`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L567) | [`CollectScriptBlocks`](../../src/tools/q3converter/Q3Icarus.cpp "CollectScriptBlocks"), [`idThread::WaitSec`](../../src/game/script/Script_Thread.cpp "idThread::WaitSec"), [`jkxNPC::Event_NavGoalStatus`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_NavGoalStatus"), [`idMover::Event_RoffStatus`](../../src/game/Mover.cpp "idMover::Event_RoffStatus") | Split by task kind. A timed wait, navigation result and mover token represent different completion conditions. Generated voice tasks can keep their own completion deadline. |
| M08 | SET and script parameters | [`Q3_SetParm`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4108), [`CTaskManager::Set`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1501) | [`FormatSourceParmSet`](../../src/tools/q3converter/Q3Icarus.cpp "FormatSourceParmSet"), [`FormatFloatVariable`](../../src/tools/q3converter/Q3Icarus.cpp "FormatFloatVariable"), [`idEntity::Event_FloatVar`](../../src/game/jkx/common/script/VariableEvents.inl "idEntity::Event_FloatVar"), [`idEntity::Event_GetWaitParm`](../../src/game/jkx/common/script/VariableEvents.inl "idEntity::Event_GetWaitParm") | The translator distinguishes source parameter slots, declared float operations and actor properties. A numeric slot alone does not identify a float variable. |
| M09 | Actor motion and posing | [`Q3_SetNavGoal`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1937), [`Q3_SetAnimUpper`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L2068), [`Q3_LookTarget`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L5860) | [`FormatActorSet`](../../src/tools/q3converter/Q3Icarus.cpp "FormatActorSet"), [`jkxNPC::Event_StartNavGoal`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_StartNavGoal"), [`jkxNPC::Event_PlayBodyAnim`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_PlayBodyAnim"), [`jkxNPC::Event_LookTarget`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_LookTarget") | Script requests are executed through native NPC navigation and animation. A full-body request spans channels and is not interchangeable with an upper-only SET. |
| M10 | Mover playback | [`Q3_Play`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L9182), [`CTaskManager::Play`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1614) | [`RoffClipIndex`](../../src/tools/q3converter/Q3Icarus.cpp "RoffClipIndex"), [`idMover::Event_StartRoff`](../../src/game/Mover.cpp "idMover::Event_StartRoff"), [`idEntity::UpdateRoff`](../../src/game/Mover.cpp "idEntity::UpdateRoff"), [`idEntity::CancelRoff`](../../src/game/Mover.cpp "idEntity::CancelRoff") | Converted mover clips advance in the SDK mover. Its token and scope allow status checks and cancellation without cancelling unrelated playback. |
| M11 | Dialogue and loop sound | [`Q3_PlaySound`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L1006), [`CTaskManager::Sound`](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp#L1217) | [`VoiceSoundMode`](../../src/tools/q3converter/Q3Icarus.cpp "VoiceSoundMode"), [`FormatLoopSound`](../../src/tools/q3converter/Q3Icarus.cpp "FormatLoopSound"), [`idEntity::Event_StartSoundShader`](../../src/game/Entity.cpp "idEntity::Event_StartSoundShader"), [`idEntity::Event_LoopSound`](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_LoopSound") | Voice channel affects attenuation and generated waits. A persistent loop uses separate start/stop semantics. A successfully translated unavailable voice cue can complete without audio. |
| M12 | Objectives and mission failure | [`Q3_SetObjective`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L722) | [`FormatObjective`](../../src/tools/q3converter/Q3Icarus.cpp "FormatObjective"), [`idEntity::Event_Objective`](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_Objective"), [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective"), [`idPlayer::FailObjective`](../../src/game/Player.cpp "idPlayer::FailObjective") | The script supplies an objective ID and operation. The player resolves presentation, changes persistent state and handles the mission-failure reason. |
| M13 | Score policy and cue override | [`Q3_SetMusicState`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4029), [`G_DynamicMusicUpdate`](../../references/OpenJK/codeJK2/game/g_main.cpp#L196) | [`FormatMusicStateSet`](../../src/tools/q3converter/Q3Icarus.cpp "FormatMusicStateSet"), [`jkxCinematicMusic::Event_Activate`](../../src/game/jkx/entity/CinematicMusic.cpp "jkxCinematicMusic::Event_Activate"), [`jkxScore::SetCinematicCue`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::SetCinematicCue"), [`jkxScore::DynamicMusicUpdate`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::DynamicMusicUpdate") | Forced music policy, a specific cinematic cue, and threat-driven track selection have different owners. The cue entity can fall back to direct sound-world playback. |
| M14 | Camera entry and exit | [`CGCam_Enable`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L77), [`CGCam_Disable`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L136) | [`FormatCamera`](../../src/tools/q3converter/Q3Icarus.cpp "FormatCamera"), [`idThread::Event_CameraBegin`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraBegin"), [`idGameLocal::SetCamera`](../../src/game/Game_local.cpp "idGameLocal::SetCamera"), [`idPlayer::EnterCinematic`](../../src/game/Player.cpp "idPlayer::EnterCinematic"), [`idPlayer::ExitCinematic`](../../src/game/Player.cpp "idPlayer::ExitCinematic") | Converted camera tags select an SDK world camera. Player input and presentation enter or leave cinematic mode at the shared game boundary. |
| M15 | Move, pan and zoom | [`CGCam_Move`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L183), [`CGCam_Pan`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L226), [`CGCam_Zoom`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L360) | [`idThread::Event_CameraMove`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraMove"), [`idThread::Event_CameraPan`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraPan"), [`idCameraView::Move`](../../src/game/Camera.cpp "idCameraView::Move"), [`idCameraView::Pan`](../../src/game/Camera.cpp "idCameraView::Pan"), [`idCameraView::Zoom`](../../src/game/Camera.cpp "idCameraView::Zoom"), [`idCameraView::GetViewParms`](../../src/game/Camera.cpp "idCameraView::GetViewParms") | Translation resolves supported destinations and durations. Q4 produces the view transform and FOV. Retail pan also accepts a direction argument, so endpoint agreement alone does not qualify the interpolation. |
| M16 | Follow a group or track a path | [`CGCam_Follow`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L436), [`CGCam_Track`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L527), [`CGCam_FollowUpdate`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L657), [`CGCam_TrackUpdate`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L878) | [`idThread::Event_CameraGroup`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraGroup"), [`idThread::Event_CameraFollow`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraFollow"), [`idThread::Event_CameraTrack`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraTrack"), [`idCameraView::FollowUpdate`](../../src/game/Camera.cpp "idCameraView::FollowUpdate"), [`idCameraView::TrackUpdate`](../../src/game/Camera.cpp "idCameraView::TrackUpdate") | Follow changes aim using a group center. Track advances camera position along named corners. These are separate operations even when used in the same shot. |
| M17 | Screen effects and video | [`CGCam_Fade`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L395), [`CGCam_Shake`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L1225) | [`FormatCamera`](../../src/tools/q3converter/Q3Icarus.cpp "FormatCamera"), [`FormatVideo`](../../src/tools/q3converter/Q3Icarus.cpp "FormatVideo"), [`idThread::Event_CameraShake`](../../src/game/script/Script_Thread.cpp "idThread::Event_CameraShake"), [`idThread::Event_VideoPlay`](../../src/game/script/Script_Thread.cpp "idThread::Event_VideoPlay"), [`idThread::Event_VideoFade`](../../src/game/script/Script_Thread.cpp "idThread::Event_VideoFade") | The retail references here cover camera effects. Video playback is a separate JKX presentation event. Shake uses milliseconds at the event boundary. |
| M18 | Skip and cancel | [`Q3_SetCinematicSkipScript`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L4699) | [`FormatCinematicSkip`](../../src/tools/q3converter/Q3Icarus.cpp "FormatCinematicSkip"), [`idThread::Event_SetCinematicSkipScript`](../../src/game/script/Script_Thread.cpp "idThread::Event_SetCinematicSkipScript"), [`idGameLocal::SetCinematicSkipScript`](../../src/game/Game_local.cpp "idGameLocal::SetCinematicSkipScript"), [`idGameLocal::SkipCinematic`](../../src/game/Game_local.cpp "idGameLocal::SkipCinematic"), [`idThread::CancelCinematicScope`](../../src/game/script/Script_Thread.cpp "idThread::CancelCinematicScope") | Skip registration associates a callback with a scope. The native skip path owns dispatch and cancellation across threads. |
| M19 | Security camera chain | [`camera_use`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L554), [`SP_misc_camera`](../../references/OpenJK/codeJK2/game/g_misc.cpp#L679), [`G_SetViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L192) | [`jkxSecurityViewCamera::Event_Use`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Event_Use"), [`idPlayer::BeginSecurityCamera`](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::BeginSecurityCamera"), [`idPlayer::ApplySecurityCameraInput`](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::ApplySecurityCameraInput"), [`jkxSecurityViewCamera::FindTarget`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::FindTarget"), [`jkxSecurityViewCamera::NotifyView`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::NotifyView") | A private player view owns interaction. The camera checks availability, supplies its own FOV, and fires the appropriate enter/exit target. Destruction can end the view. |
| M20 | View through a controlled actor | [`Q3_SetViewEntity`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L3261), [`G_SetViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L192), [`G_ClearViewEntity`](../../references/OpenJK/codeJK2/game/g_active.cpp#L166) | [`idPlayer::Event_SetViewEntity`](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::Event_SetViewEntity"), [`idPlayer::BeginRemoteView`](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::BeginRemoteView"), [`jkxMouseCamera::UpdateCommand`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::UpdateCommand"), [`jkxMouseCamera::GetViewParms`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::GetViewParms"), [`idPlayer::ClearRemoteMouse`](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::ClearRemoteMouse") | Player input steers the remote actor through a private camera. View origin follows the target. Exiting restores the player's view independently of world cinematic skip. |
| M21 | Save and restore active work | [`CSequencer::Save`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2324), [`CSequencer::Load`](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp#L2410) | [`idThread::Save`](../../src/game/script/Script_Thread.cpp "idThread::Save"), [`idThread::Restore`](../../src/game/script/Script_Thread.cpp "idThread::Restore"), [`jkxScriptRunner::Save`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Save"), [`jkxMouseCamera::Restore`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::Restore"), [`jkxScore::Restore`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Restore") | Interpreter scheduling, trigger cooldown, remote orientation and music phase have different serialized owners. Equivalent responsibilities do not imply compatible save formats. |
| M22 | Brush trigger to mission dispatch | [`Touch_Multi`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L164), [`multi_trigger_run`](../../references/OpenJK/codeJK2/game/g_trigger.cpp#L61) | [`idTrigger_Multi::Event_Touch`](../../src/game/Trigger.cpp "idTrigger_Multi::Event_Touch"), [`idTrigger_Multi::TriggerAction`](../../src/game/Trigger.cpp "idTrigger_Multi::TriggerAction"), [`idEntity::ActivateNamedTargets`](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::ActivateNamedTargets") | Physical contact and named script activation can lead to the same target. Trigger gating happens before dispatch. |
| M23 | Map transition | [`target_level_change_use`](../../references/OpenJK/codeJK2/game/g_target.cpp#L922) | [`idTarget_SessionCommand::Event_Activate`](../../src/game/Target.cpp "idTarget_SessionCommand::Event_Activate") | The shared session-command target can require the compiled map before queuing a map change. The configured Artus Mine campaign boundary records arrival and returns. |
| M24 | Caption presentation | [`CG_CaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L221), [`CG_DrawCaptionText`](../../references/OpenJK/codeJK2/cgame/cg_text.cpp#L388) | [`idPlayerView::SingleView`](../../src/game/PlayerView.cpp "idPlayerView::SingleView") | The shared view draws subtitles after the HUD. The caption display lifetime is distinct from the generated script's voice wait. |

## Variable and ownership crosswalk

Use the row IDs to reach the reads and writes in both implementations. Identically sized integers below can denote a script parameter, an actor identity, a task result or a timestamp.

| Rows | Outcast state | JKX state | Meaning and lifetime |
|---|---|---|---|
| M01 | `IBI block and member stream` | `icarusInstruction_t::offset, nextOffset, opcode; icarusTranslation_t::offset, opcode` | Byte offsets and operation identity describe conversion progress or failure. They are never a live thread program counter. |
| M02 | `self->count, wait, delay, nextthink` | `count, nextUseTime, pending` | Count survives activation. JKX converts map seconds to milliseconds when posting the event or computing the next eligible game time. pending distinguishes a scheduled invocation from cooldown. |
| M02, M04 | `self->behaviorSet[BSET_USE], activator, spawnflags` | `function, alternate_use_script, useScriptSelection, run_on_activator` | Runner selection is separate from the entity passed as the callback owner. Changing one does not retarget the other. |
| M03–M05 | `target, targetname, script_targetname, NPC_targetname` | `source_target, source_targetname, source_script_targetname, spawn_actor_alias` | Strings have different lookup domains. Spawned actors inherit the alias in both domains. The spent one-shot spawner retires its name. |
| M04 | `NPC spawner and spawned gentity` | `spawned, def_spawn_actor, combat_spawn, spawn_function` | spawned is a saved one-shot latch. The class declaration and callback name are inputs to creating the actor. |
| M05–M07 | `m_curSequence, m_curGroup, taskID` | `actorOwner, threadNum, interruptedThread, interruptingThread` | actorOwner is a spawn ID. The interruption pair stores SDK thread numbers. Neither is the retail task ID or a phase timer. |
| M07 | `task completion and duration` | `waitingUntil, waitingForThread, jkxVoiceEnd<offset>` | A thread deadline, another thread and a generated voice-task deadline are three distinct wait sources. The generated voice deadline uses script time in seconds. |
| M08 | `parmNum, parmValue` | `source_parm1 … source_parm16, slot` | Authored parameter values travel with the spawned actor. The converter interprets the operand for each supported command. |
| M10 | `taskID and ROFF playback state` | `roff_token, roff_scope, roff_start, roff_clip` | The token identifies one playback. The scope identifies the owner for cancellation. The start is game time in milliseconds and the clip is a converted index. |
| M12 | `sess.mission_objectives[objectiveID].display and .status` | `obj_* keys, obj_initialized, pending_objective_notice` | Player-owned progress and pending HUD notification have different lifetimes. Refreshing or hiding the notification must not complete an objective. |
| M13 | `scripted music state and dynamic combat evaluation` | `state, dmBeatTime, phaseStart, phaseDuration, overrideCue` | The score entity owns threat polling, playback phase and explicit cue override. An audio channel number is not a music state. |
| M14–M16 | `client_camera.info_state, origin2, panDirection, duration` | `camera_follow_group, camera_follow_angles, camera_follow_time; destination, duration at Pan` | FOLLOW retains a group and last aim update. A pan takes a destination axis. The script event accepts seconds for move/pan/zoom, while Pan accepts milliseconds. |
| M18 | `cinematic skip script` | `cinematicSkipRunner, cinematicActiveScope, cinematicSkipThread` | Game-local callback owner, active scope and executing thread are separate. A camera change alone does not identify which threads to cancel. |
| M19–M20 | `client viewEntity and viewing angles` | `privateCameraView, viewEntity, mouseAngles, commandAngles, returnAngles` | Q4 separately tracks the view provider, controlled actor, remote aim, input baseline and angles to restore. The mouse camera saves its own orientation state. |

## Shared SDK call sites

- **Script dispatch.** [`RunTargetScript`](../../src/game/Target.cpp "RunTargetScript"), [`Affect`](../../src/game/jkx/common/script/AffectEvents.inl "Affect"), [`idThread::Execute`](../../src/game/script/Script_Thread.cpp "idThread::Execute"). A target starts the translated entry function. An AFFECT creates a receiver-owned thread, and the scheduler checks interruption and world script-stop state before executing it.
- **Player view.** The [input call site](../../src/game/Player.cpp) feeds remote mouse and security camera input. [`idPlayer::CalculateRenderView`](../../src/game/Player.cpp "idPlayer::CalculateRenderView") selects the private view ahead of the game camera on the alternative-camera path. This explains why a security panel can own the view without starting a world cinematic.
- **Game and world.** [`idWorldspawn::Event_StartScore`](../../src/game/WorldSpawn.cpp "idWorldspawn::Event_StartScore"), [`StartMapScore`](../../src/game/jkx/sp/script/Score.cpp "StartMapScore"), [`idGameLocal::SkipCinematic`](../../src/game/Game_local.cpp "idGameLocal::SkipCinematic"). Worldspawn starts the score for Kejim Post and Kejim Base when the corresponding profile exists. The game-local skip path cancels work in its registered scope.
- **Actors, movers and player state.** [`StartActorCallback`](../../src/game/ai/AI.cpp "StartActorCallback"), [`jkxNPC::Event_NavGoalStatus`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_NavGoalStatus"), [`idMover::Event_RoffStatus`](../../src/game/Mover.cpp "idMover::Event_RoffStatus"), [`idEntity::Event_Objective`](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_Objective"), [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective"). These are the consumers to inspect when a script starts successfully but its next wait, movement or objective fails.
- **Subtitles.** [idPlayerView::DrawSubtitles](../../src/game/gamesys/Subtitles.inl) consumes active cues in the shared player view. The [draw call](../../src/game/PlayerView.cpp) runs after the HUD.

## Definition index for the dedicated runtime files

This index includes lifecycle and serialization functions, including those without a separate Outcast function. The crosswalk above indexes the participating shared SDK and converter definitions by responsibility.

- **CinematicMusic.cpp** (1). [`jkxCinematicMusic::Event_Activate`](../../src/game/jkx/entity/CinematicMusic.cpp "jkxCinematicMusic::Event_Activate").
- **CinematicSpawner.cpp** (4). [`jkxCinematicSpawner::Spawn`](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Spawn"), [`jkxCinematicSpawner::Save`](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Save"), [`jkxCinematicSpawner::Restore`](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Restore"), [`jkxCinematicSpawner::Event_Activate`](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Event_Activate").
- **Relay.cpp** (5). [`jkxRelay::Spawn`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Spawn"), [`jkxRelay::Save`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Save"), [`jkxRelay::Restore`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Restore"), [`jkxRelay::Event_Activate`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Event_Activate"), [`jkxRelay::Event_UseGo`](../../src/game/jkx/sp/script/Relay.cpp "jkxRelay::Event_UseGo").
- **Score.cpp** (16). [`FindScore`](../../src/game/jkx/sp/script/Score.cpp "FindScore"), [`StartMapScore`](../../src/game/jkx/sp/script/Score.cpp "StartMapScore"), [`jkxScore::~jkxScore`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::~jkxScore"), [`jkxScore::Spawn`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Spawn"), [`jkxScore::Save`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Save"), [`jkxScore::Restore`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Restore"), [`jkxScore::Channel`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Channel"), [`jkxScore::FadeCurrent`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::FadeCurrent"), [`jkxScore::Play`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Play"), [`jkxScore::PlayLoop`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::PlayLoop"), [`jkxScore::HostileThreat`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::HostileThreat"), [`jkxScore::PassedExit`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::PassedExit"), [`jkxScore::SetCinematicCue`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::SetCinematicCue"), [`jkxScore::DynamicMusicUpdate`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::DynamicMusicUpdate"), [`jkxScore::Publish`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Publish"), [`jkxScore::Think`](../../src/game/jkx/sp/script/Score.cpp "jkxScore::Think").
- **ScriptRunner.cpp** (6). [`jkxScriptRunner::Spawn`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Spawn"), [`jkxScriptRunner::Save`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Save"), [`jkxScriptRunner::Restore`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Restore"), [`jkxScriptRunner::Event_SetUseScript`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_SetUseScript"), [`jkxScriptRunner::Event_Use`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Use"), [`jkxScriptRunner::Event_Run`](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Run").
- **MouseCamera.cpp** (8). [`jkxMouseCamera::Save`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::Save"), [`jkxMouseCamera::Restore`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::Restore"), [`jkxMouseCamera::FindTarget`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::FindTarget"), [`jkxMouseCamera::ReleaseTarget`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::ReleaseTarget"), [`jkxMouseCamera::Initialize`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::Initialize"), [`jkxMouseCamera::UpdateCommand`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::UpdateCommand"), [`jkxMouseCamera::GetViewParms`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::GetViewParms"), [`jkxMouseCamera::Stop`](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::Stop").
- **SecurityViewCamera.cpp** (11). [`jkxSecurityViewCamera::~jkxSecurityViewCamera`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::~jkxSecurityViewCamera"), [`jkxSecurityViewCamera::Spawn`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Spawn"), [`jkxSecurityViewCamera::IsAvailable`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::IsAvailable"), [`jkxSecurityViewCamera::UseDelay`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::UseDelay"), [`jkxSecurityViewCamera::FindTarget`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::FindTarget"), [`jkxSecurityViewCamera::Think`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Think"), [`jkxSecurityViewCamera::GetViewParms`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::GetViewParms"), [`jkxSecurityViewCamera::NotifyView`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::NotifyView"), [`jkxSecurityViewCamera::Stop`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Stop"), [`jkxSecurityViewCamera::Event_Use`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Event_Use"), [`jkxSecurityViewCamera::Killed`](../../src/game/jkx/sp/camera/SecurityViewCamera.cpp "jkxSecurityViewCamera::Killed").

## Boundaries and verification

- **Partial translation.** [`WriteIcarusScriptWithRuns`](../../src/tools/q3converter/Q3Icarus.cpp "WriteIcarusScriptWithRuns"), [`ReadAffect`](../../src/tools/q3converter/Q3Icarus.cpp "ReadAffect") (formerly `IsInsertedDoorContinuation`), [`FormatCondition`](../../src/tools/q3converter/Q3Icarus.cpp "FormatCondition"). Literal dependency closure and recognized block shapes provide support for particular scripts. Dynamic dispatch and the semantics of unconverted scripts remain open in the [campaign evidence](jkx-sp-sourcemap.md#campaign-coverage).
- **Camera operation gaps.** [`CGCam_Roll`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L325), [`CGCam_Distance`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L640), [`CGCam_Smooth`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L1284) exist in retail. The reviewed [`FormatCamera`](../../src/tools/q3converter/Q3Icarus.cpp "FormatCamera") has no corresponding general command cases. A Q4 camera capable of reaching the same final transform does not establish support for those scripted operations.
- **ROFF scope.** [`idMover::Event_StartRoff`](../../src/game/Mover.cpp "idMover::Event_StartRoff") validates specific frame counts, clip IDs and a 50 ms interval. This is a bounded mover implementation. Retail camera ROFF uses [`CGCam_StartRoff`](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp#L1334), a separate owner.
- **Existing evidence.** See the [Kejim objectives](jkx-sp-sourcemap.md#kejim-mission-objectives), [dialogue captions](jkx-sp-sourcemap.md#kejim-in-game-dialogue-captions), [radar dish and radio](jkx-sp-sourcemap.md#kejim-radar-dish-and-radio), and [translated-script fixture](../../tools/tests/icarus_use.py). This audit checked source ownership and links. It adds no new runtime qualification.

## Naming decisions

Runner use and delayed execution retain separate entry points, as in Outcast. The saved count and millisecond use deadline have distinct names. RunTargetScript starts a validated native function; Affect selects its receiver and interruption policy.

DynamicMusicUpdate evaluates score state. Its dmBeatTime schedules the one-second threat check independently of the shorter audio polling interval. Cinematic cue playback and scripted music-state requests remain separate operations.

#### Yavin map score · 2026-12-17

The shared SP controller selects a profile using the campaign title and map. The former `jk3-score` import read Academy's `ext_data/dms.dat`, including the Yavin1b alias for Yavin1. Both maps share two loops, six transition cues and the death cue.

The muted Vulkan fixture `tools/tests/jkx_yavin_score.py` observed active playback of `swamp_explore` during Yavin1's in-engine opening and on direct Yavin1b entry. Kejim Post retained `impbaseb_explore`. These checks cover controller startup and native channel activity. They do not qualify the audible mix or every transition.

#### Automatic level music in both campaigns

Both SP servers call `Music_SetLevelName`. In Raven and OpenJK, `CG_StartMusic` passes the worldspawn intro and loop to `S_StartBackgroundTrack`. A playable file takes precedence. For dynamic music, `Music_DynamicDataAvailable` uses the requested label or the server level basename when empty. `Music_ParseLeveldata` follows aliases and boss overrides. JKX resolves those dependencies in the native scene converter and leaves playback to `StartMapScore`. The two curated banks and their map rules are retired. MP retains explicit selection with no implicit SP fallback.

The native reader resolved 26 Outcast and 24 Academy profiles, including 11 and 9 aliases respectively. The [level-only refresh](jkx-map-rules.md) reused the installed audio. Muted Vulkan runs of `tools/tests/jkx_yavin_score.py --include-base` confirmed active exploration channels on Kejim Post, Kejim Base, Yavin1 and Yavin1b. Base used the existing diagnostic build. Other levels have metadata coverage only. Audible balance and combat transitions remain unverified.

Follow and Track initialize camera state; FollowUpdate and TrackUpdate apply it to a sampled view. Move, Pan and Zoom take native Q4 destinations or FOV. Private camera input, world cinematics and SDK virtual callbacks retain their distinct owners.

The staged Release module entered Kejim Post and reported the explore score. A native script began a view at radar_cam, then requested pan, move and zoom using the existing script event names. All four requests returned success. This checks dispatch and camera state, without qualifying the appearance of the interpolation or the full opening sequence.

## SDK adapter boundary

Entity.cpp retains event registration and includes the target, variable, property and AFFECT handlers in their original order. USE iterates ordinary targets. AFFECT resolves a script receiver before scheduling its callback. A disappearing owner ends target delivery. Variable reads use the world dictionary. Unsupported actor fields and navigation goals still reach the warning paths. PlayerEvents owns player field dispatch, Objectives owns objective changes and PlayerViewControl owns remote input. These units retain translation-unit access to SDK events and local helpers. Extracted bodies match the original text before formatting, which establishes control flow preservation only.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| MX01 | [`Q3_DeclareVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L72), [`Q3_GetFloatVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L152), [`Q3_SetFloatVariable`](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp#L232) | [`idEntity::Event_FloatVar`](../../src/game/jkx/common/script/VariableEvents.inl "idEntity::Event_FloatVar"), [`idEntity::Event_GetFloatVar`](../../src/game/jkx/common/script/VariableEvents.inl "idEntity::Event_GetFloatVar") | Partial. World spawnArgs hold map-lifetime icarus_var_ floats. Declaration initializes zero only once. An undeclared update fails. String and vector registers cannot be inferred from this mapping. |
| MX02 | [`OBJ_SetPendingObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L44), [`OBJ_SaveMissionObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L63), [`OBJ_LoadMissionObjectives`](../../references/OpenJK/codeJK2/game/g_objectives.cpp#L93) | [`idPlayer::SetObjective`](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective"), [`idPlayer::RefreshObjectives`](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::RefreshObjectives") | Objective state and presentation are separate. A destination player must restore campaign state before a refreshed list can represent it. Pending-objective conversion on failure remains unverified. |
| MX03 | [`G_LoadRoff`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L416), [`G_Roff`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L483), [`G_RoffNotetrackCallback`](../../references/OpenJK/codeJK2/game/g_roff.cpp#L36) | [`ReadRoffClip`](../../src/tools/q3converter/Q3Roff.h "ReadRoffClip"), [`idMover::Event_StartRoff`](../../src/game/Mover.cpp "idMover::Event_StartRoff"), [`idEntity::UpdateRoff`](../../src/game/Mover.cpp "idEntity::UpdateRoff"), [`idEntity::CancelRoff`](../../src/game/Mover.cpp "idEntity::CancelRoff") | Split. The converter reads clip metadata, then the native mover updates world transforms during the active task. A decoded frame count is insufficient evidence for notetrack delivery. |
| MX04 | [`SP_misc_camera_focus`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L73), [`SP_misc_camera_track`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L189), [`SP_cam_point`](../../references/OpenJK/codeJK2/game/g_camera.cpp#L257) | [`idCameraView::Follow`](../../src/game/Camera.cpp "idCameraView::Follow"), [`idCameraView::FollowUpdate`](../../src/game/Camera.cpp "idCameraView::FollowUpdate"), [`ExportJK2SecurityCameras`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2SecurityCameras") | Adjacent responsibilities. Authored focus and track helpers are distinct from a player-controlled security camera. Generic control-point chains have no verified equivalence. |
| MX05 | [`TAG_Find`](../../references/OpenJK/codeJK2/game/g_ref.cpp#L139), [`TAG_GetOrigin`](../../references/OpenJK/codeJK2/game/g_ref.cpp#L256) | [`idMover::Event_MoveToTagParameter`](../../src/game/Mover.cpp "idMover::Event_MoveToTagParameter") | Partial. A mover uses a resolved target. Owner-qualified retail tag resolution still requires a fixture with repeated tag names. |
| MX06 | [`CG_CaptionText_f`](../../references/OpenJK/codeJK2/cgame/cg_servercmds.cpp#L234) | [`ExportJK2SceneCaptions`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2SceneCaptions") | The converter supplies caption data. Caption timing and cancellation on a camera change remain runtime questions. |

## Kejim Post alarm and generator qualification, December 12

The scripted test station overlapped the returning booth officer in one run. The telefrag check correctly rejected that result. The revised station starts at the end of the former forward approach, outside the return lane. It preserves the strafe, console use, alarm checks and walk across the generator trigger.

On the staged Release run, setviewpos reported touched=0 and clipWorld=0. The alarm was active. Jan accepted control_booth1 at 40,256 ms, reached it and the alarm speaker disappeared. Crossing added the officer, four troopers and a mouse droid. Four actors received orders and three fired. This is a staged encounter with test positioning and a scripted Jan starting position. It does not qualify continuous travel from spawn.

## Academy comparison

Outcast [`Q3_Set`](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp#L6529) and Academy [`CQuake3GameInterface::Set`](../../references/OpenJK/code/game/Q3_Interface.cpp#L8227). Specialized. Decode source setters before native dispatch. Academy saber color commands include saber and blade indexes. Source review only.

### Academy source adapter · 2026-12-12

`jkxQ3Convert --title jk3 --namespace jk3` supplies independent script semantics and output paths. The original positional syntax retains Outcast behavior. Both retail ICARUS 1.57 command tables agree on USE, AFFECT, WAIT, SET, RUN and task control. [Translation](../../src/tools/q3converter/Q3Icarus.cpp) preserves the source title through RUN, qualifies Academy callbacks inside namespace jk3, and rejects campaign-specific objective and failure setters until their identifier tables exist. The native INSERT fixture checked the same target and presentation request under both titles. Runtime script binding, camera sequences and progression still need separate evidence.

### Mixed actor dispatch · 2026-12-12

The [title fixture](../../tools/tests/jkx_title_runtime.py) invokes a qualified Academy callback from a shared player script. The Luke visitor has explicit Outcast identity and the resident Reborn uses its Academy definition. Both completed AFFECT and WAIT after save/load. USE translation was checked separately against intro_skip_b. Retail student behavior, completion signals, cross-title navigation and cancellation are unverified. Campaign objectives remain mission-owned.

### Yavin script dispatch and waits · 2026-12-12

Both 1.57 command tables assign 46 and 47 to SIGNAL and WAITSIGNAL. [Academy signal storage](../../references/OpenJK/code/icarus/IcarusImplementation.cpp) latches a case-sensitive name, and [the waiting task](../../references/OpenJK/code/icarus/TaskManager.cpp) consumes it. [JKX](../../src/game/jkx/common/script/AffectEvents.inl) stores encoded keys on the world. The post-reload probe checked duplicate publication, case distinction and single consumption. A pending signal across a save remains unverified.

[CheckLoop](../../references/OpenJK/code/icarus/Sequencer.cpp) resamples on entry, truncates and always enters the body once. [Q3Icarus](../../src/tools/q3converter/Q3Icarus.cpp) supports bounded integer ranges, including the student's nested random 0–3. Actor spawn translation allows a cooperative root loop with a health guard. Generic foreground translation still rejects it. Only script compilation was verified for the student actors.

[Academy client initialization](../../references/OpenJK/code/game/g_client.cpp) names the player alias player. The native script runner for source 97 resolves player_setup by USE, then the qualified Academy AFFECT reaches Jaden. Academy-exclusive Force resets accept zero only. No active drain, protection, absorption, rage or sight is provided.

### Yavin dependency audit · 2026-12-12

Shared ICARUS opcodes have title-specific operands. Follow opening → intro → intro2 and all three skip callbacks. A nested translation failure leaves the outer runner unavailable. See Academy [Set](../../references/OpenJK/code/game/Q3_Interface.cpp#L8227). [Source evidence](jkx-sp-sourcemap.md#academy-mission-dependencies). Runtime pending.

### Academy camera and visibility adapters

`Q3Icarus.cpp` maps literal camera moves and pans to `idThread::Event_CameraVector` and actor visibility settings to `jkxNPC`. Native camera interpolation and actor presentation own execution. The mixed-title fixture exercises those script calls. `treefall1` translates and `roshanger` emits sound under the selected output namespace. Lower-body animation release, objective identifiers and solid-state changes still block other programs.

### Academy objective tables

`convert_yavin.py presentation` imports the four retail languages for YAVIN1_OBJ1/2 and MISSIONFAILED_ROSH from Academy STR tables. `FormatObjective` validates Academy names and `idPlayer::SetObjective` and `RefreshObjectives` select the mission table. `roshhelp` now reaches SET_ANGERSCRIPT at 3521. `intro2` accepts the lower-only zero hold at 1405 but still requires standalone CAMERA ENABLE at 77. No live Luke leg-release qualification yet.

### Dynamic callback linkage and tree solidity

`LinkIcarusRun` resolves non-null Academy SET_ANGERSCRIPT dependencies at conversion time. `roshhelp` assigns a qualified child function to `anger_function` for `StartActorCallback`, without calling it immediately. `Event_MakeNonSolid` maps Q3_SetSolid(false) to zero contents when hidden and corpse contents otherwise. Restoring solidity with occupancy checks is still open. Standalone CAMERA ENABLE allocates a reusable native camera before Academy’s first literal MOVE and PAN. INSERT accepts cinematic body animation and its paired hold for the student actors.

### Yavin opening linkage

The opening now imports its nested RUN chain with 323 instructions. `WriteIcarusBody` resolves ROTATE TAG angles on the live reference entity, and Academy standalone MOVE starts without joining until a task requests it. `FormatPrint` limits the Windows-1252 conversion to diagnostic text. `tools/tests/jkx_yavin_scripts.py` compiled the linked chain with all three skip programs, both tree programs, roshhelp and rosh_died in the staged Yavin1b VM. This tests program compatibility, not presence of their map targets.

Academy runner ownership — `ReadAcademyScenery` and `LinkAcademyRunner` now link the BSP runner and skip dependencies directly, preserving source identity and qualified callback names. `native_programs` checks the resulting map and script together. A translated runner still needs its authored activator and cast.

### Academy cinematic actors · 2026-12-12

`ReadAcademyScenery` binds untargeted CINEMATIC spawners by NPC alias and qualifies student spawn callbacks. The passive shuttle uses a separate native mover. `convert_yavin.py --map yavin1b cast` stages six principal model definitions, nine level animations and a datapad. The Yavin1 form additionally builds the randomized student pool. Academy uses composite head, torso and leg skins. The second human female variant currently stops on `models/players/jedi_hf/hair_03_alpha`. The five-frame interactive lever needs animated MD3 handling.

Yavin1b inspection after the floor rebuild associated 365 of 624 source entities with converted outputs. The automatic help script and saber-triggered first objective transition passed. Unresolved USE targets include `howlerwaitspawn`, `run_howlers_talk` and `howler_death`. The installed archives lack `scripts/yavin1/spawn_silent.ibi` referenced by Howlers 194 and 195.

**2026-12-12 · Cinematic scope.** Yavin changes `intro_skip` to `intro_skip_b` after JA02, then to `intro2_skip` from a nested actor task. `SetCinematicSkipScript` now replaces the validated callback inside the active scope without losing its child threads. A different scope cannot replace it. The authored `end_level` request can come from the actor running an AFFECT body. Existing destination and map checks still apply.

**2026-12-12 · Academy alert control.** The shared SET translator accepts `SET_NO_ALERT_TALK`. The staged native script fixture imports matching map declarations and compiles the 14 instructions of `howlers_talk` alongside the opening, three skips, Rosh help and death and two falls. It does not supply missing Howler actors or a replacement for `spawn_silent`.

**2026-12-12 · Final runner inventory.** `convert_yavin.py inventory` separates raw program opcodes, references and emitted runner callbacks. Yavin1 has 268/339 entities with direct source bindings and both runners. Yavin1b has 365/624 and 10/16 runners. Absent runner callbacks are #20 howlers_talk, #42 rosh_puzzle, #59 Rosh_door, #230 outro, #319 getDown and #320 preGetDown. The first tree still sends two unhandled Howler targets (offsets 279 and 313), and the starting runner sends howlerwaitspawn at offset 144. The missing retail script and lack of an Academy Howler are separate dependencies. Direct bindings measure provenance, not behavioral completeness.

**2026-12-12 · Opening cast qualification.** The nine student spawners now resolve their randomized pool of twelve definitions. The full run and early skip reached Yavin1b. Use the existing Yavin1 cast step for initial publication and refresh-students to regenerate only verified student-owned assets and scratch shader inputs.

**Yavin timeline, 2026-12-12.** Academy non-task SET and voice SOUND now start without implicit completion barriers. Explicit voice tasks and signal waits keep their own completion. An active scripted clip can hold its final pose through native torso state after playback. Outcast retains its existing translator behavior.

LinkAcademyRunner exports sample identities with compiled cues. These allow the same sample to keep its localized caption if the generated cue index changes. Yavin1b generated 30 linked cues. Untranslated runners remain outside that count.

Yavin opening qualification (2026-12-12). tools/tests/jkx_yavin_opening.py exercises the live skip runner via testMission skipIf. Each of intro_skip, intro_skip_b and intro2_skip matched once, reached jk3/yavin1b and left actor 616 at 100 health. The normal dialogue route did likewise. The independent VM fixture compiled nine script roots. No movie decoding was exercised.

### Classic presentation ownership

jkxClassicHud selects Classic using CampaignTitle and cg_hudStyle. Movement bounds and individual actor overrides no longer select the interface. jkxDatapad owns campaign page selection and mission rows. Stock rendering stays in idPlayer. SP dispatch is source-reviewed. MP overlays remain deferred.

### Academy Classic datapad

Academy SP uses the map title to select Mission, Weapons and Force. Tab opens and resumes. Horizontal input skips Outcast Inventory and the unused Moves slot. The retained UI draws localized objectives and descriptions over animated Q4 materials. Yavin1b captures verified the rescue objective, available weapons and Force powers. Outcast keeps its own four pages.

### Classic objective notifications

Outcast and Academy Q3_Interface.cpp set missionInfo_Updated for objective shows and success. Classic uses the existing pending notice and close event with the retail cg_missionInfoFlashTime default of 10000 ms. Additional updates share the active deadline. Opening the datapad acknowledges the update. Stock retains the Q4 cards. Outcast cg_draw.cpp uses two lines at virtual y 320 and 345 and CG_DrawMessageLit pulses every 600 ms with sound/interface/update. Academy uses one line at y 20 and omits the gameplay lamp call. The retained UI uses its own font and CT_LTRED1 color. Muted Kejim Post and Yavin1b captures showed the two layouts and no remaining notification after closing the datapad. The Outcast sample was converted but audible playback was not evaluated.

### Classic localization and East Asian text

On 12 December 2026 the installed Classic tables passed tools/tests/jkx_classic_assets.py for 15 languages without English fallback. The check resolves 100 Outcast and 94 Academy datapad strings, 12 objective and failure strings and two notifications. The original four languages retain retail text. French and German supply explicit same-spelling tab labels omitted from the original exports. The other eleven languages use concise localized summaries and preserve title-specific Force durations and saber ranks. The Outcast DATAPAD engraving is part of the retail image.

Hungarian and Chinese were checked on both campaigns at 720p. Japanese Weapons and Korean Inventory were inspected on Yavin1b and Kejim Post respectively. This supersedes the earlier Chinese question-mark finding for these screens. Other locales have data coverage, not exhaustive visual or linguistic review.

The JKX package supplies language-specific lowpixel faces for Chinese, Japanese and Korean through normal Q4 font selection. Regenerate after adding characters with python tools/ui/build_classic_fonts.py using fonttools 4.59.2. The script subsets Noto Sans SC, JP and KR from google/fonts at 97b86ff6f36da243cc5de16185f9e82eebec2970 for the project strings, keeps the source license in LICENSES/JKX-Classic-OFL.txt and packages it as fonts/OFL.txt. No network or font generation is needed during ordinary builds.

#### Academy campaign text · 2026-12-23

The eleven supplemental Classic tables each add 157 Academy mission strings and eight inventory strings. The four retail languages still use the native imports. The staged Classic check resolved all 486 tested keys per language without fallback. The campaign check wrapped all 21 briefings per language within its text budgets. These are data checks. The separate selection layout and response catalog includes other strings outside this set.

On the Yavin1b tier fixture, the Tatooine briefing initially rendered Hungarian and Chinese UTF-8 bytes as individual atlas glyphs. The Academy selection view now passes non-ASCII labels and paragraphs to the native HUD text path for glyph selection and wrapping. The original atlas remains in use for ASCII. Both 720p Vulkan captures showed readable text after the change. The separate Accept label remained English. No full campaign playthrough or exhaustive language review is implied.

### Native campaign conversion · 2026-12-13

`jkxQ3Convert --title jk3 campaign-assets <retail-base> <task>` reads ordered retail archives. Staging validates ownership, schedules native jobs and publishes batches. Python still handles HUD and datapad layout import.

| Responsibility | Converter owner | Inputs and outputs |
|---|---|---|
| Yavin effects | [`Environment`](../../src/tools/q3converter/Q3Academy.cpp "Environment") | EFX particles, source shaders and images to BSE and material declarations |
| Objective and subtitle tables | [`Presentation`](../../src/tools/q3converter/Q3Academy.cpp "Presentation") | Four retail languages, 62 stable caption slots and three mission strings per language |
| Caption binding and callback assembly | [`Script`](../../src/tools/q3converter/Q3Academy.cpp "Script") | ICARUS sample markers to lipSync declarations. Link the fresh map unit and actor callbacks from the writable profile only. |
| Model and channel bindings | [`Actor`](../../src/tools/q3converter/Q3Academy.cpp "Actor") | Converted mesh, facial hierarchy and clip table to actor declarations |
| Cinematic dependencies | [`CastAnimations`](../../src/tools/q3converter/Q3Academy.cpp "CastAnimations") and [`Cast`](../../src/tools/q3converter/Q3Academy.cpp "Cast") | Academy IBI, NPC and saber definitions to native skin and clip jobs, then cinematic cast and prop bindings |
| Rosh voice profile | [`Voice`](../../src/tools/q3converter/Q3Academy.cpp "Voice") | Group 53 samples by cue and schedule native audio conversion |
| Opening presentation | [`Movies`](../../src/tools/q3converter/Q3Academy.cpp "Movies") | Derive clip durations from RoQ chunks and publish crawl images, music and declarations |

`python tools/tests/jkx_campaign_assets.py --q4 <Q4-root> --academy <GameData/base>` matched 36 staged files (normalizing declaration line endings), checked 53 voice, 16 cast and 12 student dependencies, and relinked all four student callbacks. The original 89,838-character script matched after resolving fresh inputs before mounted files. No movies were played. This is conversion evidence only.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

Yavin Jaden lines use the active selection and retain their script owner, attenuation and caption key. Native conversion reads the ICARUS sample references for the two staged maps. The original Jaden audio remains the male variant. Other speakers have no remap.

## Campaign program audit

Run `tools/tests/jkx_campaign_audit.py --q4 <installation> --academy <base> --outcast <base>`. The native [IcarusAudit](../../src/tools/q3converter/Q3IcarusCommands.inl "IcarusAudit") enumerates effective IBI files under scripts, including orphaned and actor-owned programs. The isolated profile's reports directory contains one TSV per title with instruction offsets, opcode, literal dependencies, text arguments and the first translation blocker per root. Each root uses the campaign sound resolver and recursive literal RUN linker. Results measure generic translation, excluding actor-specific entry adapters, runtime task execution, level reachability and asset staging.

December 15 baseline before extending objectives

| Source | Programs | Instructions | Dry translations | Blocked | Invalid |
|---|---:|---:|---:|---:|---:|
| Academy SP | 1011 | 25987 | 560 | 451 | 0 |
| Outcast SP | 1356 | 33776 | 873 | 483 | 0 |

Academy has 272 first failures at SET and 70 at AFFECT. Yavin1 has 22 dry translations among 32 roots. JK2MP lacks this campaign flow. Academy MP exposes ICARUS but rejects campaign objective operations in g_ICARUScb.c. No multiplayer implementation credit follows from these counts.

### Campaign objective dispatch

M12 looks up the presentation table from the active campaign through MissionPresentation, independently of the player movement bounds and receiving actor title. An unset title, multiplayer or absent world has no table. The shared ObjectiveState decision preserves the existing hidden, shown and completed bits. Native policy checks cover show → succeed → hide → show (1, 3, 2, 1). Before and after extraction the mixed-title Yavin1b test accepted YAVIN1_OBJ2 and rejected KEJIM_POST_OBJ1.

### Academy objective status

The earlier two-objective restriction is superseded. The native [registry](../../src/tools/q3converter/Q3Icarus.cpp "AcademyMissionKey") maps all 97 SP objective identifiers and the 12 failure names with Academy SP_INGAME entries, preserving the original three Yavin keys. The installed English, German, French and Spanish tables exported successfully. Jan, Lando and Warden are residual failure enums without Academy strings or IBI callers. The remaining JKX languages retain their existing Yavin translations.

[FormatObjective](../../src/tools/q3converter/Q3Icarus.cpp "FormatObjective") distinguishes a failed objective from mission failure. [SetObjective](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective") clears obsolete status bits on change. Failed entries leave the active list. Academy silent success bypasses both notices. GET reads LIGHTSIDE_OBJ status as pending 0, succeeded 1 or failed 2. The existing obj_ persistence path includes the status. Dark-side team and blade changes from G_CheckPlayerDarkSide and distinct failed-entry graphics remain open.

The staged mixed-title Yavin1b fixture recorded TITLE_ALIGNMENT_OK and TITLE_OBJECTIVES_OK after failing and reopening T2_RANCOR_OBJ2, silently completing LIGHTSIDE_OBJ, then setting failed status and rejecting a Kejim ID. The native campaign audit translated 610 of 1011 Academy roots (+50), including t2_rancor/failed, taspir2/setdark, taspir2/prelightsidechosen and kor1/memad. Outcast remained at 873 of 1356. These later scripts have translation evidence only.

### Actor visibility and solidity

Both SP Q3_SetInvisible implementations clear contents on hide and leave them unchanged when revealed. [Script visibility](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_SetScriptInvisible") uses native actor visibility for bound parts without cancelling navigation through idAI::Hide. Existing crystal and brush-frame operations retain their specific adapters. [TrySolid](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_TrySolid") queries occupied bodies as in SpotWouldTelefrag2. The translated requester waits and retries on overlap. Cancellation terminates the retry with the thread. Academy MP has separate callbacks in g_ICARUScb.c. No multiplayer campaign events are enabled.

The Kejim Post → Yavin1b → reload → Pit → Pit2 run rejected restoring the actor inside the player, accepted its clear position, recorded TITLE_SOLID_OK and subsequently completed camera and navigation requests. Conversion checks now translate 635 Academy and 881 Outcast roots, including the Academy Yavin invisiblenonsolid program. Cinematic actor task cancellation during a blocked retry still needs an independent check.

### Campaign exit routes

[AuditCampaignExits](../../src/tools/q3converter/Q3IcarusCommands.inl "AuditCampaignExits") records map entity identities, transition names, targets, metadata and use scripts in the isolated reports directory. All 57 Academy and 45 Outcast BSPs opened. Their 33 and 25 exits include Yavin1b entity 403 to academy1, Yavin2 to +ingameGotoTier with story 1, all fifteen optional missions to +ingameMissionSelect with ++, and separate saber and equipment menus. The native writer preserves an explicit +menu destination and the tier_storyinfo, storyhead, weapon_menu, saber_menu and spawnflags arguments. The ordinary compiled path retains its namespace. The native map fixture exercised both output forms.

Outcast target_level_change_use bit 2 suppresses mission information. Academy uses that bit for story sound and tracks tier completion. G_ChangeMap shares the death guard but dispatches + destinations to menus. Emitting a menu route does not establish execution or availability of its destination.

### Campaign selection strings

[Presentation](../../src/tools/q3converter/Q3Academy.cpp "Presentation") exports the fifteen optional mission titles, eight selectable Force labels and six controls from Academy MENUS. Each of the four retail languages produced 29 keys. The reader checks duplicates within this selection because unrelated NEW entries collide in retail English. Weapon labels use academy_classic. This verifies conversion only.

### Academy mission selection

Academy target_level_change_use records completion, tier_storyinfo and storyhead. G_ChangeMap routes + destinations to the UI. Outcast uses its own linear changelevel flow and the two multiplayer games have no SP tier selection. JKX keeps campaign decisions in [Open](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::Open") and [HandleInput](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::HandleInput"). The Q4 end-level event validates the activator and campaign. Selection uses movement, attack or use, and Back. Tier selection offers five assignments, excluding completed maps, with a return to the Academy at story counts 5–6, 11–12 and 17–18. Mandatory weapon_menu routes choose hoth2, vjun1 and taspir1 directly. The optional route offers eight upgradeable powers capped at three, two primary weapons and one explosive. Confirm checks the map, proc and weapon definitions before committing. [Store](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::Store") transfers campaign data through native SP persistence. No MP fields changed.

Staged Yavin1b entity 403 rejected absent academy1. A separate post_exit fixture entered tier one, returned from weapons to Force, returned from confirmation to weapons, and rejected missing t1_sour. This activation check does not verify the preceding authored mission chain. Story playback, full briefings, alignment review, separate saber menus and later map qualification remain open.

[Campaign fixture](../../tools/tests/jkx_campaign_selection.py) redirected the pending map to the staged Yavin1b only after the missing destination check. The initial transfer incorrectly added Bryar, then an empty default grant matched an unbound slot. The corrected restore reported story 1, weapon bits 8718 (saber, Academy pistol, E-11, disruptor and thermal detonators), Heal 1 and 300 power cells. Retail player_setup instruction 191 then reset Heal to 0 as authored. Runtime verification covers this fixture, not a later campaign map.

### Scripted facing and inserted concealment

The two SP Q3_SetAngles implementations distinguish client view angles, NPC desired yaw and entity transforms. [FormatSpatialSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatSpatialSet") handles quoted triples, vector blocks and angle tags. The generated script selects setViewAngles for the local SP player and setAngles for other entities. Q4 AI updates both current and ideal yaw. NPC pitch and roll fidelity remain unverified. Neither MP path consumes this campaign adapter.

[Runtime fixture](../../tools/tests/jkx_campaign_angles.py) converted Academy pregetdown, compiled the generated program on Pit and observed player angles 0 21 0, then restored the view. Pit has no preloaded campaign helpers. Loading another standalone translation into an already linked Yavin script namespace redeclared the existing tagged-origin helper. This test checks the generated helper, not the original cinematic. A top-level INSERT with only instantaneous NOTARGET and INVISIBLE booleans now reaches the insert event. Arbitrary task insertion remains restricted.

The native audit now translates 641/1011 Academy and 883/1356 Outcast programs. Yavin passes 26/32 generic translations. Remaining blockers include getdown weapon assignment at 599, rosh_door frame control at 163, rosh_puzzle nested affect at 1105 and three student loops. No new map geometry was generated.

### Authored Academy exit qualification

[Staged runner check](../../tools/tests/jkx_campaign_audit.py) joins the native inventory with staged entity identities and callback definitions. It found 2/2 Yavin1 script runners and 11/16 Yavin1b runners. The three student loops rejected by the generic scan already have actor-specific functions in Yavin1. Generic translation success and a live scene binding are independent.

| Yavin1b entity | Program | Current limitation |
|---|---|---|
| 42 | rosh_puzzle | Nested affect at 1105 blocks the companion puzzle. |
| 59 | Rosh_door | Start-frame control at 163 blocks the lever sequence. |
| 230 | outro | The program translates. Its runner and cinematic actors including 234 and 238 are absent from this stage. |
| 319 | getDown | Saber assignment at 599 and missing actors 321 and 322 block the scene. |
| 320 | preGetDown | The insertion now translates. The existing map still lacks this binding and its downstream scene. |

The [exit fixture](../../tools/tests/jkx_campaign_angles.py) converted the actual outro_skip IBI and invoked its callback with the staged preoutro runner as owner. After its fade, first-person request and 250 ms wait, USE at 203 reached the end_level target and rejected missing jk3/academy1. The callback returned. This verifies the exit branch in isolation. The natural encounter sequence and full outro remain open. The live log also showed an unresolved howlerwaitspawn target from runner 94 at 144. No campaign maps were rewritten.

After the menu integration the single-process Kejim Post → Yavin1b → reload → Pit → Pit2 run passed, including mixed-title damage, actor visibility and restored identity. Pit and Pit2 reported 0 and 100 armor respectively.

### Scripted actor stats

Both SP setters accept aggression 1 through 5 and ignore invalid values. [Event_SetActor](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Event_SetActor") sets the stat read by the Jedi controller. FL_UNDYING differs from Q4 AI undying, which suppresses ordinary damage. [CheckScriptDeath](../../src/game/Actor.cpp "CheckScriptDeath") processes the post-damage threshold, retaining Rosh's earlier linked-partner check. Players use the same floor. Native noGod and walkway hazards bypass protection. Multiplayer does not dispatch these campaign commands.

Native fixtures checked translation, range limits, surviving a lethal hit, bypass, nonlethal damage and already dead actors. Generic translations reached 656 Academy and 885 Outcast. No map playback or callback timing qualification in this pass.

### Academy inserted navigation

Both SP sequencers interrupt and resume on INSERT. Academy translation now permits bounded nested insertions and joins an earlier DO on the same actor across callbacks. Outcast keeps its existing narrower admission rules. Q4 actor threads own suspension and restoration. Neither MP variant uses this campaign path.

The native fixture exercises a companion → speaker → companion callback and rejects an unknown task. The archive scan moved from 656 to 671 translated Academy programs out of 1,011. Outcast stayed at 885 of 1,356. Loops, FLUSH inside INSERT and arbitrary cross-thread task results remain restricted. Live continuation remains unverified.

### Academy skip cancellation

M06 follow-up. Both SP sequencers retain the current sequence during FLUSH. Academy skip callbacks can issue FLUSH after a voice stop on their affected actor. The converter emits a channel 1 stop for a standalone null voice cue, then uses the existing actor callback cancellation. Root, nested task and branch restrictions remain. The actor event still requires an AI receiver. Multiplayer has no campaign sequencer.

The native fixture checks that a subsequent USE survives cancellation in generated code. Offline translation rose from 671 to 682 of 1,011 Academy programs. Outcast remained at 885 of 1,356. Live skip timing and sound are unverified.

### Scripted model frames

Both SP titles expose Q3_SetStartFrame, Q3_SetEndFrame and Q3_SetAnimFrame. Setting the start writes the current frame immediately regardless of the previous end. The SP script adapter accepts literals and numeric source parameters. Neither MP mode uses these callbacks.

Academy additionally preserves vertex animation on unscaled USE_NOT_BREAK scripted MD3 props without damage or independent activation. The converter validates the frame spans, retains the original mesh and remaps material records for native Q4 playback. G_Animate direction and end checks drive a 50 ms event. Shader-controlled frames remain manual. Destructible models, arbitrary looping sequences and completion callbacks need separate checks.

The five-frame Yavin switch and the authored 0–4 range agree in the inputs. The native tests checked frame assignment, reverse stepping, malformed spans, material rebinding and ordered event emission. The standalone script scan now accepts rosh_door and translates 691/1,011 Academy and 886/1,356 Outcast programs. No map was reconverted or played. Lever visibility, matching aliases in the staged map and activation of the next door remain unverified.

### Scripted movement safeguards

Both SP titles expose independent SCF_NO_FALLTODEATH and FL_NO_KNOCKBACK flags. Neither MP mode uses these campaign setters. The former prevents entry into the predicted fatal tumble without changing trigger damage, landing damage or a committed fall. The latter updates the Q4 actor flag, including the value a scripted NPC jump restores. Physical impulses that bypass that flag still require separate review.

Both SP SET_ORIGIN cases relocate an entity directly. [FormatSpatialSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatSpatialSet") validates authored numeric vectors and quoted triples. [Event_SetScriptOrigin](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_SetScriptOrigin") applies the existing humanoid waist offset only to actors, retains the converted spawner offset and leaves prop pivots unchanged. Academy also resets player departure height for landing damage. Non-humanoid pivot differences and contact after repositioning remain unverified. SET_TELEPORT_DEST is a separate operation.

Native fixtures check tagged and literal origin emission, angle validation and independent boolean flags. No maps were played.

Offline archive translation reached 713/1,011 Academy programs and 888/1,356 Outcast programs. No invalid inputs were reported. Translation does not confirm runtime behavior.

#### Retail selection screens · 2026-12-15

The native [selection importer](../../src/tools/q3converter/Q3Selection.inl) reads Academy's three ingamemissionselect tier menus, ingameforceselect, ingamewpnselect, ui.shader planet frames, ErgoEC metrics and the referenced voice and string tables. Run tools/build/convert_yavin.py selection with the installed --academy and --q4 paths to refresh an existing Academy installation. The presentation step includes this batch. The earlier briefing-only finding below predates these checks.

[Draw](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::Draw") fits the 640 × 480 menu canvas inside the display. [HandleInput](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::HandleInput") consumes Q4 commands and cursor deltas. Academy UI_AffectForcePowerLevel, UI_DecrementCurrentForcePower and UI_ForcePowerWeaponsButton inform the temporary rank, undo and Weapons control. JKX keeps the rank pending until the destination validates and retains a separate confirmation step. UI_AddWeaponSelection and UI_AddThrowWeaponSelection correspond to the two primary slots and one explosive. The retail action blocks select the response voice. The named speakers' animated menu models, tier story and alignment screens, tutorial overlays and exact transitions remain open.

[Selection checks](../../tools/tests/jkx_campaign_selection.py) resolved 512 materials including 14 sets of 32 frames, 256 glyph records, 15 voice files and 67 additional strings in each of four retail languages. Muted 1280 × 720 Yavin1b runs used a tier-one exit fixture with movement controls and separately --pointer with fixed virtual coordinates and actual attack inputs. Both followed galaxy → briefing → reply → Force → weapons, returned through Back and reached confirmation. Revoking Heal removed its gold level. Missing t1_sour preserved progression. Only the test redirected the retry to Yavin1b, restoring story 1, weapon mask 8718, Heal 1 and 300 power cells. English screens were inspected. Physical mouse sensitivity, audible dialogue and later tiers were not qualified live.

### Academy mission briefings

Retail ingamemissionselect1.menu and its tier siblings use BRIEFINGS references selected by mission. The [campaign panel](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::Draw") looks these up by map key, including T3_STAMP. The native converter now emits 15 tier entries, three Academy returns and three mandatory destinations per retail language. Return and confirmation labels use localized keys where available. Outcast uses linear exits and MP has no tier interface.

The [offline selection check](../../tools/tests/jkx_campaign_selection.py) with --briefings-only confirmed 84 nonempty staged briefing values and checked line budgets for English, French, German and Spanish. Actual rendered glyphs, tier-victory variants, alignment presentation and narrated summaries remain unverified or outstanding. No map was opened.

### Academy companion pull

The Academy campaign uses SET_FORCE_PULL in rosh_puzzle. Q3_SetForcePower sets a pending bit and the update consumes it once. Outcast exposes rank changes without that script command. Neither multiplayer mode consumes the SP script. The Academy NPC handler validates rank and the equipped animation, plays a stationary full-body or moving upper-body cast and uses existing sound and glow feedback. The door is triggered later by the authored USE, never from the cast handler.

The converter fixture checks true, false and Outcast rejection. The staged Rosh clip matched the companion skeleton. The script now translates through its end, raising Academy to 714/1,011 programs. No map playback was attempted. This covers the companion cast. General forced target displacement, timing in gameplay and the full set of forced powers remain open.

### Academy unlit cinematic hilt

Academy getdown selects WP_SABER, deactivates the saber and clears primary blade zero without yielding. The translator admits that precise sequence inside an affected receiver. A cinematic actor with hand props resolves the authored hilt or the active Academy player's configured primary on a player double. It uses the right hand binding and existing weapon removal path. Combat equip, independent blade changes and other weapon grants remain separate. The SP script adapter is absent in both MP modes. Outcast keeps its existing prop decisions.

Native checks cover the three operations and reject changing a different blade. Generic translation now succeeds for getdown, rosh_door and rosh_puzzle. This supersedes the translation blockers previously listed for entities 319, 59 and 42. The staged Yavin1b map still lacks all five listed runner bindings. No new map, animation playback or actor placement was qualified.

### Academy spawn loop ownership

Academy actor spawn callbacks may bind their execution to the actor. A standalone foreground script or a nested RUN has no such permission. The native linker now forwards the spawn context from both explicit translation and spawn-role runner conversion to the root alone. The fixture accepts the actor root and rejects the same indefinite loop as a child dependency. Outcast keeps its restricted authored patrol paths. Neither MP mode uses SP spawn scripts.

The native audit retains each generic blocker and additionally reports actor-spawn candidates. 715 of 1,011 Academy programs translate generically. Of the 296 generic failures, 26 pass under actor lifetime. Caller eligibility must be established separately. All three remaining Yavin student programs are spawn callbacks, giving 29 generic and three actor-scoped translations out of 32. Outcast passes 888 of 1,356 generic programs. Neither audit found structurally invalid input. No gameplay qualification is implied.

## Scripted blade state

Both SP Q3_SetSaberActive implementations accept explicit held blade state. Outcast requires a saber in hand. Academy also switches to a saber in inventory. Neither MP variant uses these campaign calls.

[Player](../../src/game/jkx/script/PlayerDispatch.inl) selects an owned Academy saber before applying the request through [SetSaberActive](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::SetSaberActive"). [Jedi](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetSaberActive") preserve the scripted selection during cinematic or scripted ownership. A redundant request does not replay blade travel. General NPC inventory switches, dropped or flying hilts and retail weapon-change feedback remain outside this held-state result.

TestScriptedIgnition checks both source titles and ordered on/off output. Offline generic translation reaches 724/1011 Academy and 895/1356 Outcast programs. Another 26 Academy programs translate under actor lifetime only. No campaign execution or map rebinding was checked.

### Academy cinematic animation banks

Academy's second Yavin map uses a separate humanoid GLA with overlapping BOTH_CIN numbers. The [native followup cast](../../src/tools/q3converter/Q3Academy.cpp "FollowupCast") scans getdown, rosh_puzzle and outro, building separate modelDefs for all six selectable families, twelve student meshes and the supporting cast. [Character selection](../../src/game/jkx/jk3sp/Character.cpp "characterSelection_t::Apply") keeps the selected parts, voice and tint. The first map retains its original model prefix.

After staging the original cast, duelists and player families, run tools/build/convert_yavin.py followup-cast with --q4 and --academy before refreshing yavin1b. The first batch published 86 files including 35 numbered cinematic clips. The isolated grid session instantiated cin_yavin1b_jedi_tf_model. This does not qualify every pose or appearance. The Howler uses common NPC execution, without specialist combat parity. The two Kothos roles reuse the existing duelist mesh.

### Yavin mission sequence

The Academy importer now retains cinematic and combat spawners separately, NPC death targets, the two counters, initially active touch triggers and the named toggle door. The second cinematic player bank uses aas32 for scripted movement. All 16 Yavin1b runners must bind. The retail references to spawn_silent on Howlers 194 and 195 lack a matching program at the requested path. Conversion diagnoses them and leaves them unbound. The unrelated kor1 script is not substituted.

Recompiled the original Yavin1b geometry with 54,069 reachable areas and one lighting bounce. A controlled staged run entered the getdown trigger, killed both troopers by console damage and observed the cultist, his callback, all 22 numbered camera shots and the end_level request. The skip route also issued the request. The next map academy1 is absent from the stage. An early affect of cultist_01 precedes the counter spawn, and an extra player's walking goal reported unreachable. The puzzle stalled with the gameplay companion suspended during camera control. This records encounter wiring only. Howler specialist AI, ordinary combat balance and a continuous player walkthrough remain unqualified.

#### Companion camera ownership

[SetBehaviorOrder](../../src/game/jkx/ai/NPC.cpp "jkxNPC::SetBehaviorOrder") keeps a JK3SP gameplay companion thinking while BS_CINEMATIC owns it. A subsequent behavior releases only a flag acquired by this order. The existing entity state and spawn arguments carry the flag and acquisition marker. This differs from a permanently cinematic spawn.

The original staged puzzle stopped with Rosh assigned q3_navgoal_48 and no motion during the shot. With camera updates enabled, both the isolated puzzle and combined checkpoint test completed. The lever advanced from frame 0 to 4, the door moved from (0 0 0) to (0 0 120), and Howler 193 spawned. The combined run then reached the normal exit, with an independent movement failure for the background player in the outro. The checkpoint fixture uses explicit positioning and damage to isolate campaign events.

#### Second cinematic bank qualification

The original in-place walk turned Jaden toward xtra_jaden_nav1 but timed out at (144 4288 288). The second bank now binds the shared humanoid NPC gaits with 90 and 300 units/s of root travel. In the staged run the background actor walked to (523 4028 288) and released both channels to idle in 5.12 seconds. The selected jedi_tf skin, voice and tint were preserved across the getdown and outro shots. The other five families have source bindings only for these shots.

[Checkpoint tests](../../tools/tests/jkx_yavin_exit.py) validate 16 Yavin1b runners, 12 available actor callbacks and all 42 distinct named USE targets. The campaign audit also found both Yavin1 runners. Direct entity associations now cover 271/339 and 409/624 respectively. Association counts include scenery and exclude indirect representations, so they do not measure script completeness.

#### Yavin checkpoints 2026-12-15

2026-12-18 follow-up. Runner 230 requests ja03 during the outro. The native Academy export now includes its material, duration and RoQ, also when upgrading an existing three-movie receipt. A muted Vulkan event test on Yavin1b logged normal completion at 7201 ms for 216 frames at 30 Hz. Audio content and full scene timing were not evaluated.

Tested the staged Release runtime with muted sound output and cinematics enabled. The opening fixture took intro_skip into Yavin1b with the companion present. The saber tree fixture cut both trees and confirmed rotations (-77 0 0) and (-77 -45 0) on reload.

The crossing fixture places Rosh at the takeoff marker and activates runner 221. He jumped and reached afterland1. Calling the fall script alone left the intact damage brush blocking him. The regression test now cuts brush 326 with player input before publishing the player crossing via runner 209. Rosh reached roshJumpNav2, roshLandNav2 and roshLandNav3 in order, ending near (-1880 2302 710). Usables 85 and 89 went from contents 0 to 1. This verifies the scripted route independently of the player's trigger traversal.

Run tools/tests/jkx_yavin_exit.py with --mode bindings, puzzle, crossing, chain or skip. Live modes also require --q4 pointing at the installed game. The combined chain used controlled damage and player positions, observed both troopers, the spawned cultist, 22 consecutive outro shots and the academy1 request. The skip fixture observed outro_skip.ibi and the same request. Neither trace reported a failed navigation goal. These findings supersede the earlier five missing runner bindings and walking timeout. The next map was not installed. Empty removals of dead Howlers, the pre-spawn cultist affect, a missing cultist voice reference and legacy ragdoll joint warnings remain separate findings. No continuous walkthrough or visual approval is implied.

### Academy welcome ceremony

The Academy-only sequence uses player start 75 → t397 → runner 45. Runner 24 raises the students. [SceneCast](../../src/tools/q3converter/Q3Academy.cpp "SceneCast") uses the discovered Academy ceremony bank to convert the six scene-specific cinematic clips, distinct from identically named Yavin animations. Jedi spawn flags select instructors, masters, students or ordinary Jedi. Jaden uses the player's family, parts, voice and tint. The staged ceremony adds 90 cast files and 80 scene files, including 15 speech bindings with English, French, German and Spanish captions.

[Startup](../../src/game/jkx/sp/script/CinematicSpawner.cpp "jkxCinematicSpawner::Spawn") schedules Academy cinematic aliases at time zero. With the previous 50 ms delay the opening addressed absent actors. The ICARUS translator accepts diagnostic PRINT before a voice-only task and maps SET_NOAVOID and SET_NO_ACROBATICS to actor state. For positive-radius markers [ReachedGoal](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReachedGoal") follows Academy's NPC_goal and STEER::Reached checks using native bounds and the actor origin offset. Luke used to stop at the first marker with feet 24 units below its center, outside the eight-unit radius.

On 2026-12-15 the staged [exit fixture](../../tools/tests/jkx_yavin_exit.py) verified the Yavin1b outro skip, actual Academy map load, retained Jaden configuration and authored intro skip. The combined checkpoint run used controlled positions and damage to exercise the switch (frame 0 to 4), door (120 units), troopers and cultist. All 22 outro shots ran in order. The normal transition then played all fifteen ceremony speech cues in sequence and reached all eight actor goals. Both routes requested jk3/yavin2. The opening intro skip also entered Yavin1b. The campaign audit resolved both ceremony runners and the fixture checked 60 translated cue entries. That destination is not staged, so its activation and subsequent progression remain unverified. These checks cover script execution, not visual or audio fidelity.

With Yavin actors, common assets and duelists staged, use `tools/build/convert_yavin.py` with `--map academy1 --bounces 1` and the installed `--academy` and `--q4` paths. Run `scene`, `compile`, `grid` and `publish` in order. Scene export checks the ceremony cast and rebuilds missing dependencies. Use `ceremony-cast` for an explicit cast refresh.

For an existing loose Academy1 survey export, run `--map academy1 dependencies` to supply the cast, captions and missing humanoid navigation without rebuilding geometry or lighting. The opening camera waits for Luke's first speech task to signal the next cut. A valid runner alone cannot advance it. Use the exit fixture's bindings, ceremony, skip and chain modes for repeat checks.

#### Animated response speakers · 2026-12-15

The mission menu binds each of 15 acknowledgment sounds to its speaker. [Portrait](../../src/game/jkx/jk3sp/script/Campaign.cpp "Portrait") draws an independent Q4 render world, framing the first animated cranium position. Closing the page or unloading the map frees the world. [Portraits](../../src/tools/q3converter/Q3Academy.cpp "Portraits") emits display meshes without gameplay limb and trace meshes. Luke and Kyle use menu skins, Wedge uses the rebel pilot and the protocol droid uses its own GLA and BOTH_TALK1 because the humanoid talk clip is absent. Q4 actor fill approximates Raven lighting. The staged Yavin1b response showed Kyle with his caption after explicit origin initialization. The final crop and the other speakers require separate inspection. All four models and clip paths passed the asset check. Speech audio was muted.

#### Selection tutorials · 2026-12-15

Academy's forcehelpactive opens ingameForceHelp at story 1. The active wpnselect Help button opens ingameWpnSelectHelp. Its separate embedded inst_stuff group has no weaponhelpactive call in the shipped menu. The [input handler](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::HandleInput") consumes dismissal before normal row activation. JKX keeps Back and Help side by side. The [staged selection fixture](../../tools/tests/jkx_campaign_selection.py) dismissed Force help twice, reopened equipment help with the pointer and confirmed the same weapon mask and Force allocation in both input runs. All 71 imported keys resolved in four languages. The updated response capture confirmed Kyle's framing.

#### Tier completion screens · 2026-12-15

Academy SP target_level_change_use and the gototier, missionselect and forcestatus menus drive this path. [SummaryPage](../../src/game/jkx/jk3sp/script/Campaign.cpp "SummaryPage") selects an introduction or a mission response followed by the numbered story. At four completed missions Next Mission and Return to Academy are separate choices. At five, Return enters Force Status. [ForceStatus](../../src/game/jkx/jk3sp/script/Campaign.cpp "ForceStatus") compares the sum of four light ranks to all eight allocatable ranks. The source tests ≥90%, >60%, >40% and >10% in that order. JKX treats no allocated ranks as neutral. One draw from 0 through 100 selects Kyle below 50, Luke otherwise. The selected line persists across redraws. Continue validates academy2, academy4 or academy6 before committing progression.

[RecordPower](../../src/game/jkx/sp/force/Powers.inl "jkx::RecordPower") now credits local casts in both campaigns. The Academy tier display remains a separate consumer. See [G4 accounting](jkx-systems-source-inventory.md#g3-and-g4-foundations). Kill credit uses the first opposing NPC death. Existing saber throw, missile block and regional attack counters remain with their combat owners. Secret counts display only with an available total. Full campaign secret tracking, per-counter comparison, animated transmission interference and playback in later maps remain unverified. Outcast and both MP modes have no tier menu.

The [campaign fixture](../../tools/tests/jkx_campaign_selection.py) passed both keyboard and pointer runs in staged Yavin1b, muted at 1280 × 720. The tier-one introduction drew Luke and the mission acknowledgment drew Kyle. A forced story 6 exit produced victory → story → Force Status and correctly rejected unstaged academy2. Story 8 displayed Wedge then the protocol droid and returned to the tier-two galaxy. Captures confirmed the kill label after isolating glyph lookup from temporary formatted strings. The converter check resolved 143 keys per retail language and 43 summary audio files alongside the 15 acknowledgments. Audio playback quality, the optional fourth-mission fork and an authored return to a later academy map remain unqualified.

### Academy campaign paths

The Yavin checkpoints above exercised a subset of [campaign runners](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Run"). Activation also checks pending use, count and the next legal time. The converter handles source parameter slots separately from script variables. Shared animation and navigation requests reach the receiving actor.

[INSERT](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_InsertAffect") resolves the receiver first. [SetActorOwner](../../src/game/script/Script_Thread.cpp "idThread::SetActorOwner") pairs the new thread with the previous live callback for that spawn ID and cancels its scheduled execution. Timed waits and callback completion are different outcomes. Neither the checkpoint bindings nor an outro skip prove every pending callback survives restore. ROFF notetracks and full variable lifetime remain partial.

## Outcast single-player reconciliation

Source review. M12 uses the live campaign to select the objective table. [SetObjective](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective") rejects unknown objective IDs and the Academy-only silent action in Outcast. Signal publishes into the world entity dictionary. idEntity::Save and Restore write and read spawnArgs, preserving an unconsumed signal independently of a waiting thread. This does not qualify every outstanding ICARUS task.

CGCam_Shake stores bounded intensity and duration. Event_CameraShake passes milliseconds into StartCameraShake and SingleView applies the elapsed-time check through ApplyCameraShake. No new camera capture or save round trip.

### SP voice completion

Raven Jedi-Outcast@85f5846 and Jedi-Academy@d71d53e, code/icarus/TaskManager.cpp lines 761–819 and 1194–1210. Both Go loops advance the sequencer even when Sound leaves a pending task ID. The channel precedes the sample in the script and the game callback takes them in reverse order. A task join can wait for speech. A standalone command does not.

Raven code/game/Q3_Interface.cpp, Outcast Q3_PlaySound lines 984–1092 and Academy PlaySound lines 7834–7941, return immediate success for voice above timescale 1 without starting audio. Normal speech records TID_CHAN_VOICE. OpenJK@260c59c2 renames the Academy callback PlayIcarusSound and updates string handling in both games without changing either scheduling decision.

At 19d36bdfa, WriteIcarusBody adds a blocking wait to direct Outcast speech (Kejim Post cue 106 before the loop stop). Event_StartSoundShader starts both games’ speech during fast forward. Native Q4 shaders, playback duration in seconds, localized character substitution and caption rendering remain separate from this timing comparison.

**2026-12-17 · Correction.** Direct voice playback now advances both sequences. Converted SP speech at timescale > 1 returns zero before submission. The explicit task path remains duration-based. Unlike Raven task IDs, a later interruption cannot shorten an already scheduled wait. That depends on a cancellable script task handle. The muted Vulkan opening fixture observed all nine Kejim cues and Academy transport starts at 2016, 10272 and 26112 ms. Kejim cue 2 returned 2.142 seconds at both speeds before the fix and 2.142/0 at 1×/2× afterward. Yavin cue 22 returned 2.403/0. Regeneration removed the implicit wait around cue 106. The 50-second check ends before that cue. Staged and linked JKX SHA-256 matched 0620C6932D694D13AD76D77B62B86B58661074B5CF74C0B2F2ED69DF9AE95926.

## Mission dispatch consolidation

Source review only. The block IDs below identify the decisions to revisit. Historical map observations retain their original scope. The four references use Raven Outcast 85f5846 and Academy d71d53e with OpenJK 260c59c2 as a separate comparison for both SP games and Academy MP.

### Mission runner

Mapped blocks `mission.runner.sp.1`, `mission.runner.sp.2`, `mission.runner.sp.3`.

**JK2SP, JK3SP** Raven stores the activator across delay. JKX Event_Use rejects pending, exhausted, inactive and cooling runners before posting one event. Event_Run selects the owner and RunTargetScript pushes it onto a native thread. Raven decrements a finite count before validating the activator. JKX decrements after lookup and ownership checks. Remove the activator during the last delayed use and compare whether another use remains.

**JK3MP** Academy MP scriptrunner_run can initialize an ICARUS owner and execute its behavior. JKX Event_Use rejects multiplayer. A delayed MP callback cannot start through the campaign runner. Check a one-use runner with an activating client.

JKX 6521766f1 selected the campaign boundary. OpenJK retains the SP count ordering and updates MP interface calls. Outcast MP has no corresponding campaign runner.

### Mission relay

Mapped blocks `mission.relay.sp.1`, `mission.relay.mp.1`, `mission.relay.mp.arena`.

**JK2SP, JK3SP** Activation rejects reentry and inactive relays. Delay replaces the pending event. An intermediate counter uses target2 and the final one runs the callback and primary target with the activator. Raven can rearm a counter with bounceCount. JKX retires the counter at zero. Compare two complete cycles and the last activator after a delayed repeat.

**JK2MP** Outcast MP tests team flags before choosing a random target or forwarding all uses. The W9 review supersedes the earlier missing assessment. Arena conversion routes target_relay to world_target. UseRelay filters teams and FireRelay retains the activator through FireRandom or FireGroup. [Two-client evidence](jkx-world-source-inventory.md#w9-live-qualification) covers repeated group forwarding in FFA. Check red and blue activators against one random relay separately.

**JK3MP** Academy MP also checks inactivity and script ownership. Outside Siege the shared arena route consumes wait=-1 once, including when removal falls on the next use frame. JKX SiegeTarget decrements the server counter and forwards target2 before the last use. Siege conversion rejects relay flags and use scripts. Verify the supported counter chain separately from team-filtered or random relays.

JKX 84e62163a names the SP dispatch. 09d498f34 adds the Siege path. OpenJK retains the intermediate target ordering.

### Mission trigger

Mapped blocks `mission.trigger.sp.1`, `mission.trigger.sp.2`, `mission.trigger.mp.1`, `mission.trigger.mp.2`.

**JK2SP, JK3SP** The actor and use gates precede exit timer renewal. A delayed activation owns the pending action. TriggerAction dispatches the campaign script before named targets. Both SP releases treat failed use conditions as leaving. JKX checks requirement and facing after the pending exit branch. Compare releasing Use with turning away inside a volume.

**JK2MP** Touch_Multi accepts a client before multi_trigger. Q4 filters touch class, spectators and native timing before ActivateTargets. Verify repeating and delayed touches on imported doors. No SP script dispatch follows.

**JK3MP** Academy MP also checks inactive state, alliedTeam and use conditions. The Q4 path forwards ordinary compiled targets. The JKX use-button branch is SP-only. Compare an enemy client and an idle teammate touching a use-gated trigger.

JKX dc505dc90 isolates campaign conditions. Native touch timing still governs MP. Q3Map writes mover references for arena triggers. Do not infer the full Academy trigger vocabulary from native touch delivery.

### Mission spawn

Mapped blocks `mission.spawn.sp.1`, `mission.spawn.sp.2`.

**JK2SP** Outcast NPC_Spawn_Go performs placement. JKX populates aliases and parameters before spawning the native actor and dispatches the script on that actor. The one-shot spawner retires its alias after successful creation. Compare failed placement followed by retry.

**JK3SP** Academy NPC_Spawn_Go delegates to NPC_Spawn_Do. NPC_Begin activates BSET_SPAWN. JKX separates cinematic aliases from combat actor identity before starting the callback. Check an elevated cinematic spawn alongside a combat patrol and compare which actor receives the first command.

**JK3MP** Academy MP reaches G_ActivateBehavior after NPC creation and interprets behavior names before scripts. The JKX cinematic spawner refuses multiplayer. A Siege hazard alone does not provide generic MP spawn scripts. Verify a named NPC with a spawn behavior.

JKX 70b6cb437 changed raised-floor placement before the move in 23a03b78d. OpenJK changes the Academy MP NPC_Spawn_Do signature. The original SP and MP wrappers do not own behavior dispatch.

### Mission change-level

Mapped blocks `mission.change-level.sp.1`, `mission.change-level.sp.2`.

**JK2SP** Raven calls G_ChangeMap after use behavior and controls the mission screen. JKX post_exit binds idTarget_EndLevel and checks survival and queued guilt death before the compiled destination. Original Outcast G_ChangeMap rejects death. JKX also prevents a queued retaliation death from being escaped. Compare a pending retaliation, a normal destination and the explicit Artus boundary.

**JK3SP** Academy also rejects killPlayerTimer. A plus prefix enters the menu before file validation. Ordinary exits record progression and queue a session command. JKX requires a portable same-directory map and proc. Compare an unavailable destination with a menu exit and a retail disconnect request.

**JK3MP** Academy MP runs use behavior and sends an immediate map command. JKX compiled campaign exits reject MP. Native match rotation does not implement this entity. Check a targeted MP level change independently of intermission.

The old idTarget_SessionCommand candidate only copies command. Q3Map emits post_exit and script_runner.def binds idTarget_EndLevel. JKX 87d98ca30 introduced retaliation gating and 65087a933 split Academy menu exits. OpenJK changed the MP trap interface.

### Mission selection

Mapped blocks `mission.selection.sp.1`, `mission.selection.sp.2`.

**JK3SP** Raven G_ChangeMap dispatches a plus-prefixed menu. JKX Open snapshots proposed story and tier state. HandleInput edits pending choices. Confirm checks the living player and destination before granting equipment. Try Back after allocation, then confirm an absent map. A failed destination must not consume the choice or change the loadout. Keep summary statistics separate from navigation credit.

OpenJK removes the original oldest-sound flush before the menu. Q4 owns sound resources. JKX 65087a933 introduced transactional selection and 2f656ea6c added the tier and alignment pages. Outcast has linear exits. Neither MP mode enters this campaign menu.

### Mission affect

Mapped blocks `mission.affect.sp.1`, `mission.affect.sp.2`, `mission.affect.sp.3`.

**JK2SP, JK3SP** Raven INSERT recalls the current sequence and sets a return link. JKX resolves a single script alias, records reciprocal thread IDs and cancels the suspended execute event. The destructor only wakes a matching live owner when other waits allow it. FLUSH discards earlier callbacks. Raven retains children, pending sequences and tasks. Compare nested inserts around a delayed child before assuming the receiver-wide cancellation preserves every child.

**JK3MP** Academy MP CSequencer::Affect retains INSERT and FLUSH. Q3_Use instead activates named targets. The JKX receiver rejects multiplayer. Check a second INSERT while a first actor callback sleeps. Ordinary MP target activation cannot restore the first callback.

JKX dc505dc90 resolves player versus kyle by campaign. a4950cf9d traces USE fan-out. The original return link precedes priming in both SP releases and OpenJK. Scope IDs and actor spawn IDs replace sequence pointers.

### Mission signal

**JK3MP** Academy MP Signal publishes to the ICARUS owner and completes its own GUID. WaitSignal clears the latch on the first successful check. JKX Event_ScriptSignal rejects MP. Two consumers cannot exchange the signal through the SP world dictionary. Check duplicate publication and case distinctions.

The existing SP blocks remain unchanged. The MP consume operation is live in Raven and OpenJK. Persistence is separate from consumption because codemp disables sequencer saves.

### Mission wait

Mapped blocks `mission.wait.sp.1`, `mission.wait.sp.2`.

**JK2SP, JK3SP** CTaskManager::Wait uses strict expiry and caches a random duration until completion. The translator evaluates sys.random once per wait. Native WaitSec converts to milliseconds and WaitMS adds one to the deadline. The strict integer boundary agrees for zero and integral delays. Named tasks use thread or actor completion rather than one general GUID group. Check overlapping animation and movement with different finish times.

**JK3MP** Academy MP keeps time and group waits and Q3_TaskIDComplete. Q4 thread timing is available but the campaign runner refuses MP. An MP task group cannot release a translated waiter through this route. Check two task IDs sharing one completion.

The plus-one deadline is inherited Q4 policy at c54fdfc3e. JKX eec98a7b2 extends the named navigation join separately from timed waits.

### Mission parameters

Mapped blocks `mission.parameters.sp.1`.

**JK2SP, JK3SP** The converter reads a receiver source_parm slot and emits the destination setter. Event_GetWaitParm checks slots one through sixteen and converts validated milliseconds to seconds. Raven Q3_SetParm also writes bounded strings and applies numeric increments. Reading the slot does not establish a general write path. Compare increment followed by a second read.

**JK3MP** Academy MP Set dispatches named arguments to its game interface. No MP source slot bridge reaches the campaign receiver. A wait parameter written by an MP script has no corresponding translated consumer.

JKX dc505dc90 keeps the active campaign check on wait reads. Float variable storage has a separate world lifetime.

### Mission variables

Mapped blocks `mission.variables.sp.1`, `mission.variables.sp.2`.

**JK2SP, JK3SP** Outcast Q3_DeclareVariable and Academy DeclareVariable reject redeclaration before initialization. JKX encodes case-sensitive names into world keys and preserves an existing float. Operations set, add or delete values. A map supports 256 named JKX floats. Retail also declares strings and vectors. Compare repeated declarations, case-only names, freeing and subsequent access.

JKX 63af3d598 grouped these events. The MP campaign exclusions do not assert that every multiplayer interpreter lacks variables.

### Mission task-save

Mapped blocks `mission.task-save.sp.1`, `mission.task-save.sp.2`.

**JK2SP, JK3SP** The native interpreter saves waits, scope, actor ownership, reciprocal thread IDs and the ICARUS marker. Restore reconstructs those fields and Execute checks interruption before resuming. Compare a saved inserted thread waiting on a second receiver and a campaign halted by ally retaliation. Serialized fields alone do not prove a single wakeup.

OpenJK Academy SP initializes its sequence iterator with end(). JKX 6979d26cd added the halt gate. Academy MP CSequencer::Save and Load keep the bodies behind #if 0 and return false. No MP persistence deficit follows from their names.

### Mission insert-navigation

Mapped blocks `mission.insert-navigation.sp.1`.

**JK3SP** When a named wait has no local task, Academy translation walks outward through an INSERT to the same receiver and checks for a preceding DO of a single literal navigation goal. The emitted join waits on the existing goal. Dynamic names or multiple tasks do not qualify. Check nested waits without launching the actor twice.

JKX eec98a7b2 narrowed this case. Raven CSequencer::Affect supplies the continuation mechanism. Literal resolution is a JKX translation constraint.

### Mission skip-flush

Mapped blocks `mission.skip-flush.sp.1`.

**JK3SP** Academy accepts FLUSH inside a receiver after a voice stop. JKX excludes the current callback while retiring earlier actor threads. Raven makes the surviving sequence the new root. Verify that only the continuation runs after a skip with an outstanding voice and pending child.

JKX 973acc5ec preserves the continuation. Task bodies, branches and root runs have separate translator guards.

### Mission spawn-loops

Mapped blocks `mission.spawn-loops.sp.1`.

**JK3SP** Run creates a sequence under the current owner. JKX passes actorSpawn only at depth zero. The indefinite root patrol checks both owner existence and positive health on each iteration. Nested indefinite loops test existence alone. Compare a dead actor still present in the world with a removed actor while a child run is asleep.

JKX 2a5082198 adds this lifetime rule to native translation. Do not infer the health predicate from Raven Run alone.

### Mission skip

Academy MP Q3_SetCinematicSkipScript warns and returns in both d71d53e and OpenJK. Neither MP title promises the SP cinematic continuation. The two campaign mappings retain their prior evidence.

### Mission voice

**JK3MP** Academy MP Sound only completes immediately if Q3_PlaySound permits. Voice at normal speed binds TID_CHAN_VOICE. Timescale above one skips it. Broadcast effects use a global event. The campaign dialogue path has no MP ICARUS task binding. Compare a normal voice, accelerated voice and global nonvoice cue.

OpenJK updates the shared-entity trap call. The caption command inside the disabled comment is not an active MP subtitle path.

### Mission solidity

**JK3MP** Academy MP Q3_SetSolid saves old contents and retries next frame through SolidifyOwner on overlap. Invisible entities clear contents and visible nonsolid entities use corpse contents. JKX campaign property events reject multiplayer. Check visibility restoration while occupying the requested hull before granting collision credit.

Q3_SetInvisible clears the no-draw flag on reveal without itself restoring body contents. Generic visibility is insufficient for this operation.

### Mission actor-stats

The existing SP aggression and undying mappings concern campaign actors. MP match health and Siege classes do not execute this campaign callback.

### Mission scripted-movement

The prior SP mappings own campaign relocation, push policy and fatal-fall prediction. Human MP movement prediction is separate.

### Mission model-frames

The reviewed campaign shader-frame setter is SP gated. The exclusions concern those authored props, independent of render support for animation in multiplayer.

### Mission objectives

Campaign objectives and their saves have separate lifetime from MP scoring. SiegeTarget uses replicated match objectives. See mission.relay.mp.1.

### Mission camera

Mapped blocks `mission.camera.sp.1`, `mission.camera.sp.2`, `mission.camera.sp.3`, `mission.camera.sp.4`, `mission.camera.sp.5`, `mission.camera.sp.6`, `mission.camera.sp.7`.

**JK2SP, JK3SP** Enable prepares a cut. Named destinations resolve through reference tags and Academy vectors can enter directly. Move and pan store separate position and angle deadlines. FirstPerson releases tracking. Raven chooses the shorter arc only for an unspecified axis. JKX always chooses that arc, wrapping on an exact tie. Compare a forced long arc and a zero-duration cut before resuming follow.

JKX c8425f78f aligns the camera event names and 2b48d0616 adds Academy vectors. The OpenJK pan delta retains the release direction rule. Academy MP calls CGCam_Anything in icarus/q3_interface.cpp, which only warns.

### Mission camera-follow

Mapped blocks `mission.camera-follow.sp.1`, `mission.camera-follow.sp.2`, `mission.camera-follow.sp.3`, `mission.camera-follow.sp.4`.

**JK2SP, JK3SP** Follow averages subjects and updates angles from the current origin. Track resolves a chain of at most 32 tagged corners and updates the origin before follow adjusts the view axis. Raven can adjust speed to maintain subject distance. JKX derives travel from elapsed time and authored speed. Compare a stopped subject, a moving subject and an interrupted move at a corner.

MX04 remains adjacent. SP_misc_camera_focus and SP_misc_camera_track assign aliases. CGCam_Track looks up a path corner, while SP_cam_point has only disabled code in both releases. Those three candidates do not drive interpolation. OpenJK removes unused slowDown state. Academy MP Follow and Track are warning stubs.

### Mission fade

Mapped blocks `mission.fade.sp.1`.

**JK2SP, JK3SP** Raven sets the destination immediately at zero duration. JKX emits an immediate source fade followed by a timed destination fade in seconds. This preserves the authored endpoints. Check a second fade during the first and distinguish playback fade from a video transition.

The two MP exclusions concern the scripted camera. Native screen effects remain available.

### Mission shake

Mapped blocks `mission.shake.sp.1`.

**JK2SP, JK3SP** The thread validates integral milliseconds and forwards amplitude. The player view caps it at 16, stores the start and duration and perturbs a copy of the active view. The local render sample leaves gameplay random state untouched. Check expiry, a paused menu and a replacement shake. The Academy overload with rumble changes controller feedback only.

JKX 250476fd7 established the camera shake path. Raven Academy cg_camera.cpp lines 1378 and 1395 share visual state. OpenJK removes platform feedback from the compared entry.

### Mission security-view

Mapped blocks `mission.security-view.sp.1`, `mission.security-view.sp.2`, `mission.security-view.sp.3`.

At 6521766f1 the Outcast spawn gate blocked Academy chains. W8 moved the receiver to shared SP and enabled Academy map conversion. M19 follows g_misc.cpp camera_use in 85f5846 and d71d53e. The security panel key check is separate.

Both SP titles require player activation, fire target3 before entry and retain the original return angles across camera changes. Holding use past the deadline resolves target2 again. Missing successors release the view through target4. A non-camera successor keeps the existing view. Broken cameras remain selectable. Destruction clears collision, exits an active feed and fires closetarget.

Outcast adds block exit. Academy and the OpenJK Outcast backport suppress input for 500 ms after a positive jump exit. JKX applies that delay to both movement and saber input. See [W8 security receivers](jkx-world-source-inventory.md#w8-security-receivers) for native fixture coverage and pending live checks.

### Mission remote-view

Mapped blocks `mission.remote-view.sp.1`, `mission.remote-view.sp.2`, `mission.remote-view.sp.3`.

**JK2SP, JK3SP** Raven restricts the setter to the player and resolves a named view entity. JKX resolves a living visible ground droid and starts a private camera. Clearing restores control without replacing the world cinematic. The target search is narrower than G_SetViewEntity. Compare switching between two droids, a named nondroid and clearing while zoomed.

JKX 8d649d1c3 and ac399e9f7 connect ground-droid navigation to view ownership. Academy MP Q3_SetViewEntity only warns. A class directory alone does not determine the live SP player gate.

### Mission captions

Mapped blocks `mission.captions.sp.1`.

**JK2SP, JK3SP** The retail caption command resolves text and the client draws it on its own schedule. SingleView invokes DrawSubtitles above the HUD. The sound world supplies up to two active cues. Compare overlapping lines, cancellation during camera changes and speaker labeling. Script wait completion is independent of audio visibility.

OpenJK changes the Academy CG_CaptionText signature by dropping y. Q4 history 374080d44 adds speaker labels. JKX supplies line bindings. The presentation mapping does not claim that every cancellation path was heard.

### Mission music

Mapped blocks `mission.music.sp.1`, `mission.music.sp.2`.

**JK2SP, JK3SP** Q3_SetMusicState resolves the authored token. JKX writes music_request on music_controller and polls the selected score profile. Death precedes cinematic override and automatic threat selection. Check a forced action state during an override and the death-to-silence transition. The automatic threat scan is a separate responsibility.

JKX 747bf79d7 names the dynamic update. Academy MP Q3_SetMusicState reports unsupported, independently of native match audio.

### Mission navigation

Mapped blocks `mission.navigation.sp.1`.

**Shared SP route execution, 2026-12-18.** After assignment, [ScriptedMove](../../src/game/ai/AI.cpp "idAI::ScriptedMove") keeps an ICARUS goal pending when both initial route attempts fail with a valid goal and AAS. [State_ScriptedMove](../../src/game/ai/AI_States.cpp "idAI::State_ScriptedMove") retries every 250 ms under the existing no-progress timeout. Stationary movement preserves the watchdog clock while waiting. The original task still requires actual arrival. This does not revive a task already terminated before a save.

Yavin1b runner 221 failed at `afterland1` after the Force jump in the interactive log. The original obstruction is unknown. Replaying the remaining orders in a copy of the quicksave with that marker temporarily out of reach reproduced the abort on the previous build. With retries, Rosh reached the marker and all three later goals. A separate one-second watchdog test reported one failed goal without resuming after expiry. Run `tools/tests/jkx_yavin_exit.py --mode crossing --delay-landing --q4 <path>` to exercise the jump, wait, player saber cut and subsequent crossing in a fresh map.

**JK2SP, JK3SP** Both SP setters can clear the goal or resolve a tag before a named entity. JKX resolves a goal, dispatches jump and noclip separately and checks arrival before requiring AAS. A goal already reached stops prior travel (fd272e0e0). Assignment is distinct from later movement success. Tag precedence and null cancellation need separate comparison.

**JK3MP** Raven d71d53e g_ICARUScb.c line 4818 warns for SET_NAVGOAL. OpenJK 260c59c2 adds Q3_SetNavGoal and invokes it from the setter. The OpenJK MP extension lacks an equivalent JKX MP script dispatch. A shared NPC event does not establish a network mission entry point.

### Mission animation

Mapped blocks `mission.animation.sp.1`.

**JK2SP, JK3SP** Q3_SetAnimUpper resolves the animation before SetUpperAnim. The JKX event passes upperOnly to PlayAnimation which checks torso availability and leg separation before ScriptedAnim. A rejected clip returns false. Compare torso playback independently from task and hold deadlines. OpenJK SP whitespace edits do not change that request.

**JK3MP** Raven MP calls SetUpperAnim after a valid table lookup. The asset presence check in the comment is inactive. JKX PlayAnimation rejects multiplayer before touching the channel (6521766f1).

### Mission look

Mapped blocks `mission.look.sp.1`.

**JK2SP, JK3SP** The look setter selects an entity independently of travel. JKX clears null or none, then rejects unresolved or self targets before passing a live destination to Event_LookAt. Check explicit clears while another native focus type owns the actor. A target name is not a permanent yaw.

**JK3MP** Raven Q3_LookTarget emits a warning. OpenJK adds client validation, target resolution and assignment. The JKX event explicitly declines MP. The missing behavior belongs to the OpenJK extension only.

JKX c66997244 connects Academy actors to the SP path. dc505dc90 preserves mode isolation.

### Mission roff

Mapped blocks `mission.roff.sp.1`, `mission.roff.sp.2`.

**JK2SP, JK3SP** Play and Q3_Play initiate motion. G_LoadRoff supplies the track to G_Roff. JKX validates prebaked frame counts and a 50 ms interval, samples any active clip, then stores a fresh token and base pose. UpdateRoff interpolates offsets and completes at the last frame. No general notetrack callback runs there. Separate effect bindings cannot prove delivery of arbitrary notes.

**JK3MP** Academy MP caches PLAY_ROFF, records TID_MOVE_NAV, seeds origin and angles, links the entity and requests engine playback. The SP event rejects MP. Native transform interpolation alone cannot start or complete this task.

JKX bba58460e and d390d5198 cover hallway and walkway movement. The callback mapping points at the missing dispatch site. Compare the Raven notes separately from the OpenJK Academy callback edits.

### Mission mover-tags

Mapped blocks `mission.mover-tags.sp.1`.

**JK2SP, JK3SP** TAG_GetOrigin uses TAG_Find with owner and generic fallback. OpenJK replaces strlwr with Q_strlwr for the generic key. JKX resolves a single q3_ref_tag name before validating the mover and applying native travel time. Unique tags work by construction. Same-name tags under two owners cannot be disambiguated by this lookup.

**JK3MP** The Academy MP tag reader supplies ownername and searches occupied slots before trying the generic owner. JKX rejects multiplayer tagged moves and lacks the owner lookup.

JKX 0beec4497 introduced tag moves. Event_MoveToTagParameter resolves the parameter only. The lookup resides in Event_MoveToTag.

### Mission forced-pull

Mapped blocks `mission.forced-pull.sp.1`. See [target selection](../../src/game/jkx/jk3sp/force/ScriptThrow.inl "jkxNPC::ScriptThrowJK3") and [throw execution](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity").

**JK3SP** Q3_SetForcePower sets or clears the bit. Raven and OpenJK call ForceThrow with pull enabled while the forced bit suppresses resistance, then clear it. JKX a3431e188 consumes script_force_pull before ordinary behavior. At that revision the cast only set the pose, sound and deadline.

2026-12-18. Moving or crouching selects an upper-body cast. A valid request now pulls eligible actors once. Rank-one Yavin1b trials showed no displacement on cancellation or while fighting a Howler alongside Jaden. With no enemy, Jaden moved from X -90.50 to -118.73 toward Rosh. Rank three and non-actor interactions remain unqualified. The separate chain fixture observed the switch advance from frame 0 to 4, the door rise 120 units and Howler 193 spawn.

The subsequent getdown encounter requests cultist_01 before the trooper counter creates actor 196. Academy CSequencer::ParseAffect (code/icarus/Sequencer.cpp) warns and skips an unresolved target. Do not replay that block on a later spawn. The controlled chain observed both troopers and actor 196 after their deaths. Empty removals of already absent Howlers remain visible diagnostics.

The 2026-12-18 controlled chain completed 22 outro shots, the Academy ceremony and its yavin2 request. That run exposed an empty cinematic hilt despite reaching the exit. After [correcting the second hilt setting](jkx-saber-source-inventory.md#implementation-saber-campaign-hilt-selection), the encounter fixture observed Jaden's prop and animation, the cultist hunting player1 and both authored skips. The isolated pull fixture now skips the opening cinematic and waits for grounded actors. Cancellation kept X at -90.50 and one impulse moved Jaden to -111.67 at the earlier 24-frame sample. These checks use placement and damage commands. They do not prove an uninterrupted playthrough.

### Mission display-hilt

Mapped blocks `mission.display-hilt.sp.1`.

**JK3SP** Retail has separate weapon, saber and blade setters. JKX 4a211b936 folds exactly WP_SABER, false and blade zero off into one Academy hand attachment inside a nested non-task sequence. The configured hilt may be visible without activating a combat blade. Check the getdown hand transform and reject folding across an intervening instruction. This covers no arbitrary blade mask.

### Mission ignition

Mapped blocks `mission.ignition.sp.1`.

**JK2SP** Raven Outcast requires a held saber. Player and Jedi events dispatch to independent weapon and actor methods. JKX declines unavailable equipment. Compare repeated requests and the underwater ignition veto independently from the authored state.

**JK3SP** Raven Academy switches an owned saber immediately and marks it ready before applying state. JKX b66bbbc98 does so for a living player. The NPC event goes directly to the Jedi setter. A disarmed or unequipped Jedi can reject a request where retail selects the owned weapon. Compare the same command with an inactive inventory saber on each receiver.

### Mission scene-bank

Mapped blocks `mission.scene-bank.sp.1`, `mission.scene-bank.sp.2`.

**JK3SP** Retail G_SetG2PlayerModelInfo binds the selected rig at spawn. JKX 76c652dbe uses the cinematic prefix before native animation resolution and carries voice, color and skin into the selected actor. Compare identical BOTH_CIN names in two scenes with the same configured family. Scene playback evidence does not establish interchangeable animation indices.

### Mission yavin-sequence

Mapped blocks `mission.yavin-sequence.sp.1`, `mission.yavin-sequence.sp.2`.

**JK3SP** NPC_Spawn_Go and target_counter_use split actor startup from subsequent activations. JKX resolves the spawn function before construction and retires the alias after success. Relay decrements once per accepted use and routes intermediate uses to target2. Check the second death activates the cultist once. A repeated event after zero must not restart the encounter. The later Academy welcome ceremony evidence supersedes the earlier missing destination for academy1 only.

JKX 1699487dd separates the cast from companions. c9b107328 connects the outro. The two Event_Activate receivers are the cinematic spawner and relay respectively.

### Mission academy-ceremony

Mapped blocks `mission.academy-ceremony.sp.1`, `mission.academy-ceremony.sp.2`.

**JK3SP** Native SelectSpawnPoint posts activation at zero delay. JKX c9b107328 schedules the Academy cast immediately so aliases exist before the first AFFECT. SceneCast converts the student bank. For spawn flag 4 Raven rotates through the three families following Jaden. OpenJK draws from twelve with up to twenty attempts to avoid Jaden. JKX draws one variant without that exclusion. Check repeated student spawns against the selected family.

Start 75 targets t397. Preserve the 2026-12-15 checks under [Academy welcome ceremony](#academy-welcome-ceremony). Neither MP session owns the ceremony.

### Mission alignment

Mapped blocks `mission.alignment.sp.1`, `mission.alignment.sp.2`.

**JK3SP** Q3_SetObjective invokes G_CheckPlayerDarkSide specifically on failure of LIGHTSIDE_OBJ. OpenJK retains that condition and normalizes display booleans. JKX bae84820e exposes status 2 through obj_alignment to converted conditions. Raven sets both team fields to TEAM_FREE and optionally colors every blade red. JKX records status without applying those changes. Check hostile targeting and both hilts on failure, then update an unrelated objective and check no retrigger.

The second block identifies where the allegiance handoff is absent. Silent completion and reading the status are separate outcomes.

## Script service discovery

In the two SP games and Academy MP, the task manager reads the current block and time stamp. Group completion compares completed tasks with the recorded task set. Replacing a channel through Q3_TaskIDSet completes the old task before installing the new ID. Resolverator traced [Event_StartSoundShader](../../src/game/Entity.cpp "idEntity::Event_StartSoundShader") through event registration, character sound selection and emitter lookup. The SP [voice timing review](#sp-voice-completion) covers direct playback and the remaining duration-based join limitation. Academy MP instead marshals a request through server shared memory. SP evidence cannot qualify that path.

The ICARUS game interface and instance methods support registration, lookup and cleanup. Retail eligibility checks script names and behavior slots. [Restore](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Restore") reads pending runner state without posting a second event. Restoring the native Q4 object graph does not prove every actor wait is cancellable. Academy MP disables the sequencer save and load bodies. The variable helpers still exist, but require a live caller before assigning persistence scope.

For both campaigns resolverator traced [SetPendingObjectives](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetPendingObjectives") from Killed. Raven loops the fixed slot array and fails displayed pending entries. JKX iterates declared objective IDs only, preserving metadata under the same prefix. This reviews the death branch independently of mission completion and map transfer.

## Consolidated discovery scope

### Scope mission-guilt-deadline

**Resolve the delayed penalty for killing a protected ally** · `mission.guilt-deadline`

The penalty changes team vulnerability and player survival after the initiating kill. It needs a deadline check independent of friendly damage.

- **JK2SP** · applies · Expired guilt timer can kill the player, stop scripting, delay respawn and expose the team. Remove protected status after the scripted friendly death condition. `game/g_main.cpp:G_CheckEndLevelTimers`, `game/g_combat.cpp:G_MakeTeamVulnerable`
- **JK2MP** · excluded · Multiplayer team penalties have no campaign guilt deadline.
- **JK3SP** · applies · Expired guilt timer can kill the player, stop scripting, delay respawn and expose the team. Remove protected status after the scripted friendly death condition. `game/g_main.cpp:G_CheckEndLevelTimers`, `game/g_combat.cpp:G_MakeTeamVulnerable`
- **JK3MP** · excluded · Multiplayer team penalties have no campaign guilt deadline.

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery), [frame and lifetime discovery](jkx-modes-source-inventory.md#frame-and-lifetime-discovery).

### Scope mission-key-drop

**Transfer mission key identity to a stationary drop** · `mission.key-drop`

The type of key and its target survive carrier death independently of ordinary inventory drops.

- **JK2SP** · applies · Distinguish goodie and security key creation, stopped motion and transfer of key identity. `game/g_combat.cpp:G_DropKey`
- **JK2MP** · excluded · Match pickups do not transfer the SP security-key target.
- **JK3SP** · applies · Distinguish goodie and security key creation, stopped motion and transfer of key identity. `game/g_combat.cpp:G_DropKey`
- **JK3MP** · excluded · Match pickups do not transfer the SP security-key target.

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

### Scope mission-pilot-quota

**Limit trigger admission by active pilot count** · `mission.pilot-quota`

The trigger checks a population limit before an individual pilot can select a vehicle.

- **JK2SP** · excluded · Only Academy SP admits pilots through this campaign trigger.
- **JK2MP** · excluded · Only Academy SP admits pilots through this campaign trigger.
- **JK3SP** · applies · Check active pilot count at trigger admission against the autonomous pilot cap. `game/AI_GalakMech.cpp:Pilot_ActivePilotCount`
- **JK3MP** · excluded · Only Academy SP admits pilots through this campaign trigger.

Discovery evidence in [native npc context discovery](jkx-npc-source-inventory.md#native-npc-context-discovery).

### Scope mission-victory-callback

**Offer the kill to the victory script before default reactions** · `mission.victory-callback`

An accepted behavior suppresses subsequent fallback reactions. Kill attribution alone cannot qualify this branch.

- **JK2SP** · applies · Try the winner victory behavior before default speech or combat reactions. `game/g_combat.cpp:G_CheckVictoryScript`
- **JK2MP** · excluded · Outcast MP lacks the scripted NPC victory callback.
- **JK3SP** · applies · Try the winner victory behavior before default speech or combat reactions. `game/g_combat.cpp:G_CheckVictoryScript`
- **JK3MP** · applies · Try the winner victory behavior before default speech or combat reactions. `game/g_combat.c:G_CheckVictoryScript`

Discovery evidence in [lethal hit discovery](jkx-combat-source-inventory.md#lethal-hit-discovery).

## JKX reverse scope

### Reverse mission-academy-force-ranks

**Apply Academy-only scripted Force ranks** · `mission.academy-force-ranks`

Dynamic ICARUS assignment differs from initial known ranks and allocation. JKX also stops active powers when their rank reaches zero.

- **JK2SP** · excluded · Q3_Set lacks the five Academy-specific level setters.
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · SET_FORCE_RAGE_LEVEL through SET_FORCE_SIGHT_LEVEL permit changes during play. `game/Q3_Interface.cpp:CQuake3GameInterface::Set`, `game/Q3_Interface.cpp:Q3_SetForcePowerLevel`
- **JK3MP** · excluded · The MP Q3_Set rank cases stop at SET_FORCE_LIGHTNING_LEVEL.

JKX caller evidence in `reverseDiscovery` under `mission.academy-force-ranks` covers `jk3sp`.

### Reverse mission-alignment-summary

**Choose the alignment debrief response** · `mission.alignment-summary` → `mission.selection`

The story outcome already includes alignment summaries. This selection is independent of mission.alignment allegiance changes.

- **JK2SP** · excluded · Outcast advances directly between campaign levels without a selectable tier debrief.
- **JK2MP** · excluded · Outcast MP arena selection has no campaign tier state.
- **JK3SP** · applies · The menu evaluates allocated light and dark powers for the response. `ui/ui_main.cpp:UI_CalcForceStatus`, `ui/ui_main.cpp:UI_RunMenuScript`
- **JK3MP** · excluded · Academy MP loadouts do not consume SP tier completion data.

JKX caller evidence in `reverseDiscovery` under `mission.alignment-summary` covers `jk3sp`.

### Reverse mission-summary-speaker

**Select the tier debrief speaker** · `mission.summary-speaker` → `mission.selection`

The story and response outcomes cover mission-specific speaker selection and suppressed story audio.

- **JK2SP** · excluded · Outcast advances directly between campaign levels without a selectable tier debrief.
- **JK2MP** · excluded · Outcast MP arena selection has no campaign tier state.
- **JK3SP** · applies · Tier story metadata and Force status determine story and response context. `game/g_target.cpp:target_level_change_use`, `ui/ui_main.cpp:UI_CalcForceStatus`
- **JK3MP** · excluded · Academy MP loadouts do not consume SP tier completion data.

JKX caller evidence in `reverseDiscovery` under `mission.summary-speaker` covers `jk3sp`.

### Reverse mission-camera-destruction

**Fire camera destruction targets and release the viewer** · `mission.camera-destruction`

A lethal camera hit fires closetarget even when nobody watches. Voluntary exits are mission.security-view. JKX currently uses the attacker as activator.

- **JK2SP** · applies · Outcast clears a matching private view and fires closetarget. `game/g_misc.cpp:camera_die`
- **JK2MP** · excluded · Outcast MP has no campaign camera_die chain.
- **JK3SP** · applies · Academy fires target4 only when watched and always activates closetarget. `game/g_misc.cpp:camera_die`
- **JK3MP** · excluded · Academy MP has no matching security camera death callback.

JKX caller evidence in `reverseDiscovery` under `mission.camera-destruction` covers `jk2sp`, `jk3sp`.

### Reverse mission-crystal-property

**Set a scripted prop scale** · `mission.crystal-property`

Generic visibility is already mission.solidity. The distinct setter is SET_SCALE. JKX limits scale to a specific crystal and stores an integer legacy value.

- **JK2SP** · applies · Outcast stores the script value in entity state scale. `game/Q3_Interface.cpp:Q3_SetScale`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · Academy also assigns self->s.scale. `game/Q3_Interface.cpp:Q3_SetScale`
- **JK3MP** · applies · Academy MP writes client iModelScale in percent when present. `game/g_ICARUScb.c:Q3_SetScale`

JKX caller evidence in `reverseDiscovery` under `mission.crystal-property` covers `jk2sp`.

### Reverse mission-location

**Read the current scripted location** · `mission.location`

Querying a location differs from assigning a navigation goal or waiting to enter one. JKX queries containing entity bounds.

- **JK2SP** · applies · SET_LOCATION reads the containing Outcast location. `game/Q3_Interface.cpp:Q3_GetString`, `game/g_trigger.cpp:G_GetLocationForEnt`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · The Academy query fails on an empty location. `game/Q3_Interface.cpp:CQuake3GameInterface::GetString`, `game/g_trigger.cpp:G_GetLocationForEnt`
- **JK3MP** · excluded · Q3_GetString returns zero for SET_LOCATION and Q3_SetLocation explicitly reports unsupported.

JKX caller evidence in `reverseDiscovery` under `mission.location` covers `jk2sp`, `jk3sp`.

### Reverse mission-loop-sound

**Assign or stop a scripted sound loop** · `mission.loop-sound`

The script changes the active sample independently of voice, score and renderer sound tracking. JKX treats an empty sample as stop.

- **JK2SP** · applies · Outcast clears a loop for NULL or NONE. `game/Q3_Interface.cpp:Q3_SetLoopSound`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · Academy resolves a sample or clears the looping sound. `game/Q3_Interface.cpp:Q3_SetLoopSound`
- **JK3MP** · applies · The MP callback also handles NULL and NONE. `game/g_ICARUScb.c:Q3_SetLoopSound`

JKX caller evidence in `reverseDiscovery` under `mission.loop-sound` covers `jk2sp`, `jk3sp`.

### Reverse mission-named-kill

**Kill a scripted victim** · `mission.named-kill`

KILL enters death handling and differs from removing an entity. JKX suppresses knockback before Killed.

- **JK2SP** · applies · Resolve self, enemy or named target before invoking death. `game/Q3_Interface.cpp:Q3_Kill`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · The Academy interface dispatches the resolved victim through death handling. `game/Q3_Interface.cpp:CQuake3GameInterface::Kill`
- **JK3MP** · applies · The Academy MP ICARUS game callback calls victim death logic. `game/g_ICARUScb.c:Q3_Kill`

JKX caller evidence in `reverseDiscovery` under `mission.named-kill` covers `jk2sp`, `jk3sp`.

### Reverse mission-named-removal

**Remove scripted targets without combat death** · `mission.named-removal`

REMOVE handles group cleanup separately from killing. JKX protects world and player and has no enemy operand in its translated remove path.

- **JK2SP** · applies · Resolve self, enemy or named victims and schedule removal. `game/Q3_Interface.cpp:Q3_Remove`, `game/Q3_Interface.cpp:Q3_RemoveEnt`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · Academy forwards matches to entity cleanup without scripted kill. `game/Q3_Interface.cpp:Q3_Remove`, `game/Q3_Interface.cpp:Q3_RemoveEnt`
- **JK3MP** · applies · The game callback forwards matching entities to Q3_RemoveEnt. `game/g_ICARUScb.c:Q3_Remove`, `game/g_ICARUScb.c:Q3_RemoveEnt`

JKX caller evidence in `reverseDiscovery` under `mission.named-removal` covers `jk2sp`, `jk3sp`.

### Reverse mission-runner-switch

**Replace the use callback at runtime** · `mission.runner-switch`

Raven can rewrite BSET_USE independently of runner delay or limit. JKX only accepts converter-enabled crystal alternates.

- **JK2SP** · applies · SET_USESCRIPT replaces the Outcast use behavior. `game/Q3_Interface.cpp:Q3_Set`, `game/Q3_Interface.cpp:Q3_SetBehaviorSet`
- **JK2MP** · excluded · Outcast MP has no game-side ICARUS callbacks.
- **JK3SP** · applies · The Academy setter forwards SET_USESCRIPT to BSET_USE. `game/Q3_Interface.cpp:CQuake3GameInterface::Set`, `game/Q3_Interface.cpp:Q3_SetBehaviorSet`
- **JK3MP** · applies · The MP ICARUS setter also selects BSET_USE. `game/g_ICARUScb.c:Q3_Set`, `game/g_ICARUScb.c:Q3_SetBehaviorSet`

JKX caller evidence in `reverseDiscovery` under `mission.runner-switch` covers `jk2sp`.

### Reverse mission-score-crossfade

**Crossfade dynamic track transitions** · `mission.score-crossfade`

After exit selection JKX alternates Q4 channels only on successful playback. The index includes both playback updates in the shared SP client.

- **JK2SP** · applies · OpenJK builds the client mixer for both campaigns. S_UpdateBackgroundTrack updates the active and outgoing tracks and the inner update applies the fade volume. `client/snd_dma.cpp:S_UpdateBackgroundTrack`, `client/snd_dma.cpp:S_UpdateBackgroundTrack_Actual`
  - JKX `bfbc90e79` · partial · Raven and OpenJK use a one-second linear gain ramp for ordinary changes. JKX alternates Q4 channels and FadeDB converts to gain before interpolation. The death cue starts at full volume in S_SwitchDynamicTracks, whereas Play fades every incoming cue up from -60 dB. The native loop also lacks the retail rewind overlap. `mission.score-crossfade.sp.decision`
- **JK2MP** · excluded · Outcast MP plays the CS_MUSIC intro and loop without the campaign threat controller.
- **JK3SP** · applies · OpenJK builds the client mixer for both campaigns. S_UpdateBackgroundTrack updates the active and outgoing tracks and the inner update applies the fade volume. `client/snd_dma.cpp:S_UpdateBackgroundTrack`, `client/snd_dma.cpp:S_UpdateBackgroundTrack_Actual`
  - JKX `bfbc90e79` · partial · Raven and OpenJK use a one-second linear gain ramp for ordinary changes. JKX alternates Q4 channels and FadeDB converts to gain before interpolation. The death cue starts at full volume in S_SwitchDynamicTracks, whereas Play fades every incoming cue up from -60 dB. The native loop also lacks the retail rewind overlap. `mission.score-crossfade.sp.decision`
- **JK3MP** · excluded · Academy MP map music does not run G_DynamicMusicUpdate.

JKX caller evidence in `reverseDiscovery` under `mission.score-crossfade` covers `jk2sp`, `jk3sp`.

### Reverse mission-score-exit

**Admit a transition at an authored cue** · `mission.score-exit`

JKX PassedExit checks the loop seam and 300 ms window. The index includes the shared client/snd_music.cpp cue decision.

- **JK2SP** · applies · The shared SP music engine tests elapsed playback against authored exits and returns the transition and destination entry time. `client/snd_music.cpp:Music_AllowedToTransition`
  - JKX `bfbc90e79` · partial · DynamicMusicUpdate consumes PassedExit and reads the cue and destination offset from the map profile. Both Raven releases and OpenJK accept a marker up to 300 ms ahead or behind playback to tolerate slow frames. JKX selects the most recent past marker by simulation time, including across a loop seam. At 100 ms before an isolated marker only Raven and OpenJK admit it. `mission.score-exit.sp.decision`
- **JK2MP** · excluded · Outcast MP plays the CS_MUSIC intro and loop without the campaign threat controller.
- **JK3SP** · applies · The shared SP music engine tests elapsed playback against authored exits and returns the transition and destination entry time. `client/snd_music.cpp:Music_AllowedToTransition`
  - JKX `bfbc90e79` · partial · DynamicMusicUpdate consumes PassedExit and reads the cue and destination offset from the map profile. Both Raven releases and OpenJK accept a marker up to 300 ms ahead or behind playback to tolerate slow frames. JKX selects the most recent past marker by simulation time, including across a loop seam. At 100 ms before an isolated marker only Raven and OpenJK admit it. `mission.score-exit.sp.decision`
- **JK3MP** · excluded · Academy MP map music does not run G_DynamicMusicUpdate.

JKX caller evidence in `reverseDiscovery` under `mission.score-exit` covers `jk2sp`, `jk3sp`.

### Reverse mission-score-start

**Start authored map music** · `mission.score-start`

Choosing the initial track precedes music state overrides. JKX uses a title-qualified profile and rejects MP in StartMapScore.

- **JK2SP** · applies · Outcast reads CS_MUSIC and starts the parsed intro and loop. `cgame/cg_main.cpp:CG_StartMusic`
- **JK2MP** · applies · Outcast MP starts the configured pair through trap_S_StartBackgroundTrack. `cgame/cg_main.c:CG_StartMusic`
- **JK3SP** · applies · Academy submits CS_MUSIC through the client background track API. `cgame/cg_main.cpp:CG_StartMusic`
- **JK3MP** · applies · Academy MP parses both CS_MUSIC tokens and calls trap->S_StartBackgroundTrack. `cgame/cg_main.c:CG_StartMusic`

JKX caller evidence in `reverseDiscovery` under `mission.score-start` covers `jk2sp`, `jk3sp`.

### Reverse mission-score-threat

**Switch combat music from nearby threats** · `mission.score-threat`

Automatic exploration versus action selection differs from mission.music forced requests. JKX HostileThreat omits some retail danger tests.

- **JK2SP** · applies · Outcast scans the 2048-unit region for combat and danger. `game/g_main.cpp:G_DynamicMusicUpdate`
- **JK2MP** · excluded · Outcast MP plays the CS_MUSIC intro and loop without the campaign threat controller.
- **JK3SP** · applies · Academy evaluates battle and danger before updating automatic music. `game/g_main.cpp:G_DynamicMusicUpdate`
- **JK3MP** · excluded · Academy MP map music does not run G_DynamicMusicUpdate.

JKX caller evidence in `reverseDiscovery` under `mission.score-threat` covers `jk2sp`, `jk3sp`.

## Retail-first discovery

### Retail first callers

These definitions already had candidate assignments. The findings below confirm only the source consumer or explain why it remains uncertain. They preserve the original comparison axes, implementation state and gameplay evidence.

- mapped `mission.objectives` · JK2SP × 2, JK3SP × 2 · `OBJ_LoadMissionObjectives`, `OBJ_SaveMissionObjectives`. MX02 covers campaign objective state. OBJ_LoadObjectiveData and OBJ_SaveObjectiveData transfer the mission_objectives array in the OBJT chunk. Scope concerns this data only, not whole-save equivalence or failure conversion.
- mapped `npc.cinematic` · JK3SP × 1 · `Q3_SetFireWeaponNoAnim`. CQuake3GameInterface::Set switches SCF_FIRE_WEAPON_NO_ANIM. NPC_BSCinematic gates direct FireWeapon by NoAnimFireDelay and resets it via NPC_AttackDebounceForWeapon. Only this consumer is in cinematic scope. ShootThink also uses the timing helper.

### Retail first icarus

Follow script dispatch from typed operands to the receiver and completion. Compare named target resolution separately from the prior Q3_Use evidence under mission.affect when promoting proposals.

- supporting `mission.camera-follow` · JK2SP × 5, JK3SP × 5 · `CGCam_Distance`, `CGCam_FollowDisable`, `CGCam_TrackEntUpdate`. Manage camera distance and stop entity tracking or following without ending the shot.
- new `mission.letterbox` · JK2SP × 2, JK3SP × 2 · `CGCam_DrawWideScreen`, `CGCam_UpdateBarFade`. Update and draw the widescreen bars independently of a camera color fade.
- new `mission.camera-ownership` · JK2SP × 2, JK3SP × 2 · `CGCam_Init`, `CMD_CGCam_Disable`. Initialize camera state and transfer active view control when cinematics begin or end.
- new `mission.camera-roll` · JK2SP × 2, JK3SP × 2 · `CGCam_Roll`, `CGCam_SetRoll`. Change scripted roll independently of position and pan.
- supporting `mission.camera` · JK2SP × 3, JK3SP × 3 · `CGCam_SetAngles`, `CGCam_SetPosition`, `CGCam_Update`. Initialize and update camera pose, roll and lens interpolation and process manual release.
- new `mission.camera-zoom` · JK2SP × 1, JK3SP × 3 · `CGCam_SetFOV`, `CGCam_Zoom2`, `CGCam_ZoomAccel`. Change scripted field of view, including accelerated zoom and direct FOV updates.
- supporting `mission.roff` · JK2SP × 3, JK3SP × 7 · `CGCam_NotetrackProcessFov`, `CGCam_Roff`, `CG_RoffNotetrackCallback`. Camera track start and stop surround ROFF notetrack dispatch for lens changes.
- supporting `mission.fade` · JK2SP × 1, JK3SP × 1 · `CGCam_SetFade`. Install the camera fade values used by the interpolator.
- supporting `mission.shake` · JK2SP × 1, JK3SP × 1 · `CGCam_UpdateShake`. Apply the active camera shake during shot updates.
- new `mission.camera-smoothing` · JK2SP × 1, JK3SP × 1 · `CGCam_UpdateSmooth`. Filter camera movement over the requested smoothing interval.
- excluded · JK2SP × 2, JK3SP × 2 · `CG_CameraAutoAim`, `CG_CameraAutoTrack`. Auto aim and auto track contain no executable decisions in the two campaign trees.
- excluded · JK2SP × 3, JK3SP × 3 · `SP_cam_point`, `cam_ctrl_point_link`, `cam_point_link`. The legacy camera point linking callbacks have no executable bodies.
- supporting `mission.camera-follow` · JK2SP × 2, JK3SP × 2 · `SP_misc_camera_focus`, `SP_misc_camera_track`. Validate named camera focus and tracking targets.
- new `mission.script-association` · JK2SP × 2 · `ICARUS_AssociateEnt`, `ICARUS_LinkEntity`. Bind a game entity to the interpreter and maintain its association on removal.
- new `mission.script-registry` · JK2SP × 5 · `ICARUS_GetScript`, `ICARUS_PrecacheEnt`, `ICARUS_Shutdown`. Register and retrieve compiled scripts and precache dependencies before execution. Actor-runner limits apply later.
- excluded · JK2SP × 1 · `Svcmd_ICARUS_f`. The log subcommand only changes ICARUS tracing verbosity and the debug entity filter.
- supporting `mission.roff` · JK2SP × 4, JK3SP × 6 · `G_FreeRoff`, `G_LoadCachedRoffs`, `G_ValidRoff`. Manage cached authored motion tracks across initialization and saves.
- new `mission.mover-interpolation` · JK3MP × 9 · `Blocked_Mover`, `Q3_Lerp2Pos`, `moverCallback`. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks.
- new `mission.actor-relocation` · JK3MP × 1 · `MoveOwner`. Relocate to a specified position or another entity. The deferred MoveOwner callback retries occupied destinations.
- excluded · JK3MP × 1 · `G_DebugPrint`. G_DebugPrint reports script diagnostics only.
- excluded · JK3MP × 10 · `Q3_AddLHandModel`, `Q3_Face`, `Q3_ScrollText`. The Academy MP camera, hand prop, face and text callbacks explicitly warn that the feature is unsupported.
- new `mission.server-variables` · JK3MP × 4 · `Q3_GameSideCheckStringCounterIncrement`, `Q3_GetFloat`, `Q3_GetString`, `Q3_GetVector`. Propagate typed ICARUS values through the server register and game callback path. Campaign save restoration is separate.
- new `mission.animation-query` · JK3MP × 3 · `Q3_GetAnimBoth`, `Q3_GetAnimLower`, `Q3_GetAnimUpper`. Read active upper or lower animation state for script expressions.
- new `mission.lower-animation` · JK3MP × 2 · `Q3_SetAnimLower`, `SetLowerAnim`. Schedule a legs animation with its own completion task.
- supporting `mission.animation` · JK3MP × 1 · `SetUpperAnim`. Query and set supported actor animation channels through the server script bridge.
- supporting `mission.mover-tags` · JK3MP × 1 · `Q3_GetTag`. Read the named tag transform through the MP callback.
- new `mission.server-aggression` · JK3MP × 1 · `Q3_SetAggression`. Server script setter overrides combat aggression in NPC stats.
- new `mission.aim-parameters` · JK3MP × 3 · `Q3_SetAim`, `Q3_SetShootDist`, `Q3_SetShotSpacing`. Set weapon aim, shooting distance or shot spacing through the command interface.
- new `mission.actor-vitals` · JK3MP × 2 · `Q3_SetArmor`, `Q3_SetHealth`. Change current health or armor through script commands, separate from undying and threshold policy.
- new `mission.actor-senses` · JK3MP × 5 · `Q3_SetEarshot`, `Q3_SetVFOV`, `Q3_SetVisrange`. Write hearing, field-of-view, vigilance and sight thresholds used by NPC detection.
- new `mission.actor-name` · JK3MP × 1 · `Q3_SetFullName`. Set the display name independently of targetname or script lookup.
- new `mission.actor-gait` · JK3MP × 3 · `Q3_SetRunSpeed`, `Q3_SetWalkSpeed`, `Q3_SetYawSpeed`. Set authored run, walk and turn rates rather than issuing a new movement goal.
- new `mission.speech-policy` · JK3MP × 4 · `Q3_SetAlertTalk`, `Q3_SetCombatTalk`, `Q3_SetGreetAllies`, `Q3_SetNoResponse`. Enable or suppress alert chatter, combat speech, greetings and responses per actor before squad debouncing.
- new `mission.fire-policy` · JK3MP × 4 · `Q3_SetAltFire`, `Q3_SetDontFire`, `Q3_SetDontShoot`, `Q3_SetFireWeapon`. Set fire mode, forced shooting and restrictions on firing or being shot.
- new `mission.actor-heading` · JK3MP × 5 · `Q3_SetAngles`, `Q3_SetDYaw`, `Q3_SetLockAngle`. Set actor facing, desired pitch or yaw and control facing locks independently of translation.
- new `mission.actor-relocation` · JK3MP × 4 · `Q3_SetCopyOrigin`, `Q3_SetOrigin`, `Q3_SetOriginOffset`, `Q3_SetTeleportDest`. Relocate to a specified position or another entity. The deferred MoveOwner callback retries occupied destinations.
- new `mission.motion-input` · JK3MP × 1 · `Q3_SetVelocity`. Write forced movement input or velocity directly rather than authoring a navigation goal.
- excluded · JK3MP × 10 · `Q3_SetAnimFrame`, `Q3_SetDisableShaderAnims`, `Q3_SetForceInvincible`. The server logs unsupported animation, skip, cleanup or timed property requests without applying them.
- supporting `npc.orders` · JK3MP × 3 · `Q3_SetBState`, `Q3_SetDefaultBState`, `Q3_SetTempBState`. Set default, current or temporary NPC behavior from a script.
- excluded · JK3MP × 4 · `Q3_SetCaptionTextColor`, `Q3_SetCenterTextColor`, `Q3_SetScrollTextColor`, `Q3_SetTextColor`. Caption, center and scroll colors forward to the unsupported MP text color stub.
- supporting `mission.navigation` · JK3MP × 1 · `Q3_SetCaptureGoal`. Resolve the requested capture destination.
- new `mission.movement-orders` · JK3MP × 8 · `Q3_SetChaseEnemies`, `Q3_SetNoAvoid`, `Q3_SetWalking`. Change chase, flee, stance, march, route preference and avoidance flags.
- new `mission.entity-count` · JK3MP × 1 · `Q3_SetCount`. SET_COUNT changes the entity counter rather than a script parameter slot.
- new `mission.entity-delay` · JK3MP × 1 · `Q3_SetWait`. Alter wait or delayed-script timing on the entity independently of ICARUS WAIT.
- new `mission.enemy-orders` · JK3MP × 4 · `Q3_SetEnemy`, `Q3_SetIgnoreAlerts`, `Q3_SetLookForEnemies`, `Q3_SetNoTarget`. Assign a target or change perception and targeting permissions.
- supporting `npc.leader` · JK3MP × 2 · `Q3_SetFollowDist`, `Q3_SetLeader`. Assign leader identity and preferred following distance.
- new `mission.power-limits` · JK3MP × 3 · `Q3_SetForcePowerLevel`, `Q3_SetNoAcrobatics`, `Q3_SetNoForce`. Set available power rank and actor movement or Force restrictions.
- excluded · JK3MP × 3 · `Q3_SetForwardMove`, `Q3_SetFriction`, `Q3_SetRightMove`. Forward movement, lateral movement and friction validate the target then report unsupported MP operations.
- new `world.usable-visibility` · JK3MP × 1 · `Q3_SetFuncUsableVisible`. SetFuncUsableVisible controls display independently of the retry timer for restoring solid contents.
- new `mission.actor-gravity` · JK3MP × 1 · `Q3_SetGravity`. Set gravity on a script-selected entity.
- new `mission.freeze` · JK3MP × 1 · `Q3_SetICARUSFreeze`. Suspend and resume a named script owner.
- excluded · JK3MP × 12 · `Q3_SetIgnoreEnemies`, `Q3_SetMoreLight`, `Q3_SetPlayerLocked`. These MP entity setters only warn that enemy, inventory, location, presentation or control overrides are unsupported.
- new `mission.damage-guards` · JK3MP × 5 · `Q3_SetIgnorePain`, `Q3_SetNoFallToDeath`, `Q3_SetUndying`. Apply entity damage, death, pain and knockback restrictions.
- new `world.activation-state` · JK3MP × 1 · `Q3_SetInactive`. SET_INACTIVE changes the activation gate rather than forwarding a use request.
- new `world.player-use-gate` · JK3MP × 1 · `Q3_SetPlayerUsable`. SET_PLAYER_USABLE changes whether direct player interaction is allowed.
- new `mission.retarget` · JK3MP × 3 · `Q3_SetRemoveTarget`, `Q3_SetTarget`, `Q3_SetTargetName`. Replace a script recipient, removal target or lookup name.
- new `npc.server-saber-toggle` · JK3MP × 1 · `Q3_SetSaberActive`. Resolve explicit saber activation or automatic enemy acquisition through server saber state checks.
- excluded · JK3MP × 8 · `Q3_SetShaderAnim`, `Q3_SetUseSubtitles`, `Q3_SetWidth`. MP warnings reject shader, shield, frame, target2, subtitles, vampire, view or width changes without implementing those actions.
- new `mission.time-scale` · JK3MP × 1 · `Q3_SetTimeScale`. Set the simulation timescale through script.
- supporting `mission.look` · JK3MP × 2 · `Q3_SetViewTarget`, `Q3_SetWatchTarget`. Resolve script-requested facing and persistent watch targets.
- new `mission.equip-weapon` · JK3MP × 1 · `Q3_SetWeapon`. Equip an actor through a script-driven weapon assignment.
- supporting `mission.wait` · JK3MP × 1 · `Q3_TaskIDClear`. Clear a server task identifier when the owner releases the wait.
- supporting `mission.solidity` · JK3MP × 1 · `SolidifyOwner`. Retry actor solidification after obstruction.
- new `mission.mover-interpolation` · JK2SP × 9, JK3SP × 7 · `Blocked_Mover`, `Q3_Lerp2Origin`, `moverCallback`. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks.
- new `mission.actor-relocation` · JK2SP × 1, JK3SP × 1 · `MoveOwner`. Relocate to a specified position or another entity. The deferred MoveOwner callback retries occupied destinations.
- new `mission.interpreter-lifetime` · JK2SP × 3, JK3SP × 10 · `CQuake3GameInterface::CQuake3GameInterface`, `CQuake3GameInterface::~CQuake3GameInterface`, `Interface_Init`. Create the game interface and own interpreter context, sequence IDs, allocation and shutdown separately from entity runner activation.
- new `mission.script-registry` · JK2SP × 1, JK3SP × 7 · `CQuake3GameInterface::LoadFile`, `CQuake3GameInterface::PrecacheScript`, `Q3_ReadScript`. Register and retrieve compiled scripts and precache dependencies before execution. Actor-runner limits apply later.
- new `world.activation-state` · JK3SP × 2 · `CQuake3GameInterface::Activate`, `CQuake3GameInterface::Deactivate`. The game interface delegates entity activation and deactivation to the inactive flag setter.
- new `mission.script-association` · JK3SP × 4 · `CQuake3GameInterface::AssociateEntity`, `CQuake3GameInterface::FreeEntity`, `CQuake3GameInterface::InitEntity`, `CQuake3GameInterface::ValidEntity`. Bind a game entity to the interpreter and maintain its association on removal.
- new `mission.interpreter-lifetime` · JK3SP × 1 · `CQuake3GameInterface::MaxFloat`. Provide the numeric bound requested by interpreter logic.
- new `mission.sequence-dispatch` · JK3SP × 1 · `CQuake3GameInterface::RunScript`. Start or update a registered program through the interpreter independently of map-trigger cooldowns.
- new `mission.camera-ownership` · JK3SP × 2 · `CQuake3GameInterface::CameraDisable`, `CQuake3GameInterface::CameraEnable`. Initialize camera state and transfer active view control when cinematics begin or end.
- supporting `mission.camera` · JK3SP × 2 · `CQuake3GameInterface::CameraMove`, `CQuake3GameInterface::CameraPan`. Dispatch Academy camera activation, translation, pan, roll and lens changes.
- new `mission.camera-roll` · JK3SP × 1 · `CQuake3GameInterface::CameraRoll`. Change scripted roll independently of position and pan.
- new `mission.camera-zoom` · JK3SP × 1 · `CQuake3GameInterface::CameraZoom`. Change scripted field of view, including accelerated zoom and direct FOV updates.
- supporting `mission.camera-follow` · JK2SP × 3, JK3SP × 6 · `CQuake3GameInterface::CameraDistance`, `Q3_CameraGroup`, `Q3_CameraGroupZOfs`. Bind camera group, tracking distance, offset and requested tracking point.
- supporting `mission.fade` · JK2SP × 1, JK3SP × 1 · `CQuake3GameInterface::CameraFade`, `Q3_CameraFade`. Send the requested cinematic color and fade duration to camera execution.
- supporting `mission.roff` · JK2SP × 1, JK3SP × 3 · `CQuake3GameInterface::CameraPath`, `CQuake3GameInterface::Play`, `CQuake3GameInterface::PrecacheRoff`, `Q3_CameraPath`. Resolve camera paths and preload or play authored motion.
- supporting `mission.shake` · JK3SP × 1 · `CQuake3GameInterface::CameraShake`. Forward camera shake amplitude and duration.
- new `mission.text-display` · JK2SP × 7, JK3SP × 7 · `CQuake3GameInterface::CenterPrint`, `Q3_SetCaptionTextColor`, `SetTextColor`. Send centered or scrolling messages and select separate script text colors.
- excluded · JK2SP × 1, JK3SP × 2 · `CQuake3GameInterface::DebugPrint`, `CQuake3GameInterface::Svcmd`, `Q3_DebugPrint`. Developer print and ICARUS console entry points do not choose ordinary mission outcomes.
- new `mission.condition` · JK2SP × 1, JK3SP × 1 · `CQuake3GameInterface::Evaluate`, `Q3_Evaluate`. Evaluate typed operands and comparison operators before branching.
- supporting `mission.variables` · JK2SP × 4, JK3SP × 11 · `CQuake3GameInterface::FreeVariable`, `CQuake3GameInterface::SetVar`, `Q3_SetVar`. Resolve typed data, declaration state, relative increments and script variable assignment.
- supporting `mission.affect` · JK2SP × 1, JK3SP × 1 · `CQuake3GameInterface::GetByName`, `Q3_GetEntityByName`. Resolve an entity by script identity before applying a remote sequence.
- supporting `mission.mover-tags` · JK2SP × 1, JK3SP × 1 · `CQuake3GameInterface::GetTag`, `Q3_GetTag`. Read the position or angle associated with a named reference tag.
- supporting `mission.wait` · JK2SP × 2, JK3SP × 1 · `CQuake3GameInterface::GetTime`, `Q3_GetTime`, `Q3_GetTimeScale`. Provide the simulation clock and time scale to timed requests.
- new `mission.freeze` · JK2SP × 1, JK3SP × 2 · `CQuake3GameInterface::IsFrozen`, `Q3_SetICARUSFreeze`. Inspect or change the execution freeze state of an ICARUS owner.
- new `mission.prisoner-count` · JK3SP × 1 · `CQuake3GameInterface::PrisonerObjCheck`. Update the prisoner objective counter on a matching script variable change.
- new `mission.random` · JK3SP × 1 · `CQuake3GameInterface::Random`. Draw script-requested random values from the gameplay generator.
- supporting `mission.named-removal` · JK2SP × 2, JK3SP × 4 · `CQuake3GameInterface::Remove`, `MakeOwnerInvis`, `Q3_SetSafeRemove`, `RemoveOwner`. Hide or safely remove a named recipient and release the temporary removal helper.
- new `mission.named-use` · JK3SP × 1 · `CQuake3GameInterface::Use`. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. Touch gating is separate.
- supporting `mission.task-save` · JK3SP × 7 · `CQuake3GameInterface::VariableLoad`, `CQuake3GameInterface::VariableSave`, `CQuake3GameInterface::get_saved_game_file`. Persist the script variable tables and access the active game save stream. STL_ITERATE represents a serialization loop.
- excluded · JK3SP × 2 · `STL_ITERATE@1`, `STL_ITERATE@2`. The index captured a loop macro inside variable serialization. It is not a separate callable definition.
- new `mission.equip-weapon` · JK2SP × 1, JK3SP × 2 · `G_SetWeapon`, `Q3_SetWeapon`. Translate requested campaign weapon identifiers before changing an actor's equipment.
- new `mission.actor-width` · JK2SP × 2, JK3SP × 2 · `InflateOwner`, `Q3_SetWidth`. Resize the hull through SET_WIDTH and retry expansion while occupied.
- excluded · JK2SP × 1, JK3SP × 1 · `MakeOwnerEnergy`. MakeOwnerEnergy frees the temporary helper without applying an energy effect.
- new `mission.hand-props` · JK2SP × 4, JK3SP × 4 · `Q3_AddLHandModel`, `Q3_AddRHandModel`, `Q3_RemoveLHandModel`, `Q3_RemoveRHandModel`. Add or remove a model on the actor's left or right hand.
- supporting `combat.detach` · JK3SP × 1 · `Q3_DismemberLimb`. Translate a script-selected hit location into a sever request.
- new `mission.face-expression` · JK2SP × 1, JK3SP × 1 · `Q3_Face`. Request an actor-specific facial expression and hold.
- new `mission.animation-query` · JK2SP × 3, JK3SP × 3 · `Q3_GetAnimBoth`, `Q3_GetAnimLower`, `Q3_GetAnimUpper`. Read active upper or lower animation state for script expressions.
- new `mission.animation-hold` · JK2SP × 1, JK3SP × 1 · `Q3_SetAnimHoldTime`. Extend or alter scripted animation hold time independently of animation selection.
- new `mission.lower-animation` · JK2SP × 2, JK3SP × 2 · `Q3_SetAnimLower`, `SetLowerAnim`. Schedule a legs animation with its own completion task.
- supporting `mission.animation` · JK2SP × 1, JK3SP × 1 · `SetUpperAnim`. Read current clips, apply channel changes and establish hold deadlines.
- supporting `world.security-key` · JK3SP × 1 · `Q3_GiveSecurityKey`. Give the campaign key through script inventory.
- new `mission.objective-reset` · JK2SP × 1, JK3SP × 1 · `Q3_ObjectiveClearAll`. Clear objective state en masse apart from the display and completion operations.
- new `mission.area-portal` · JK2SP × 1, JK3SP × 1 · `Q3_SetAdjustAreaPortals`. Set scripted area portal adjustment policy.
- new `mission.aim-parameters` · JK2SP × 3, JK3SP × 3 · `Q3_SetAim`, `Q3_SetShootDist`, `Q3_SetShotSpacing`. Set weapon aim, shooting distance or shot spacing through the command interface.
- new `mission.actor-vitals` · JK2SP × 2, JK3SP × 2 · `Q3_SetArmor`, `Q3_SetHealth`. Change current health or armor through script commands, separate from undying and threshold policy.
- new `mission.actor-senses` · JK2SP × 5, JK3SP × 5 · `Q3_SetEarshot`, `Q3_SetVFOV`, `Q3_SetVisrange`. Write hearing, field-of-view, vigilance and sight thresholds used by NPC detection.
- new `mission.actor-name` · JK2SP × 1 · `Q3_SetFullName`. Set the display name independently of targetname or script lookup.
- new `mission.actor-gait` · JK2SP × 3, JK3SP × 3 · `Q3_SetRunSpeed`, `Q3_SetWalkSpeed`, `Q3_SetYawSpeed`. Set authored run, walk and turn rates rather than issuing a new movement goal.
- new `mission.speech-policy` · JK2SP × 4, JK3SP × 4 · `Q3_SetAlertTalk`, `Q3_SetCombatTalk`, `Q3_SetGreetAllies`, `Q3_SetNoResponse`. Enable or suppress alert chatter, combat speech, greetings and responses per actor before squad debouncing.
- new `mission.fire-policy` · JK2SP × 4, JK3SP × 4 · `Q3_SetAltFire`, `Q3_SetDontFire`, `Q3_SetDontShoot`, `Q3_SetFireWeapon`. Select alternate or forced fire and independent fire or targeting restrictions.
- new `mission.actor-heading` · JK2SP × 5, JK3SP × 5 · `Q3_SetAngles`, `Q3_SetDYaw`, `Q3_SetLockAngle`. Set actor facing, desired pitch or yaw and control facing locks independently of translation.
- new `mission.actor-relocation` · JK2SP × 4, JK3SP × 4 · `Q3_SetCopyOrigin`, `Q3_SetOrigin`, `Q3_SetOriginOffset`, `Q3_SetTeleportDest`. Relocate to a specified position or another entity. The deferred MoveOwner callback retries occupied destinations.
- new `mission.motion-input` · JK2SP × 3, JK3SP × 3 · `Q3_SetForwardMove`, `Q3_SetRightMove`, `Q3_SetVelocity`. Write forced movement input or velocity directly rather than authoring a navigation goal.
- supporting `npc.orders` · JK2SP × 3, JK3SP × 3 · `Q3_SetBState`, `Q3_SetDefaultBState`, `Q3_SetTempBState`. Override active, default or temporary behavior.
- supporting `npc.jet-cycle` · JK3SP × 1 · `Q3_SetBobaJetPack`. Explicitly request Boba jetpack activation from a campaign script.
- new `mission.render-flags` · JK2SP × 1, JK3SP × 3 · `Q3_SetBroadcast`, `Q3_SetMoreLight`, `Q3_SetRenderCullRadius`. Set broadcast, extra lighting and cinematic cull radius independently of gameplay targeting.
- supporting `mission.navigation` · JK2SP × 1, JK3SP × 1 · `Q3_SetCaptureGoal`. Set the actor's capture goal through its script interface.
- new `mission.movement-orders` · JK2SP × 9, JK3SP × 9 · `Q3_SetChaseEnemies`, `Q3_SetLean`, `Q3_SetWalking`. Modify march, stance, movement speed mode, chase and routing preferences.
- new `mission.cleanup-damage` · JK2SP × 1, JK3SP × 1 · `Q3_SetCleanDamagingEnts`. Remove existing threats at a scripted cleanup boundary.
- new `mission.entity-count` · JK2SP × 1, JK3SP × 1 · `Q3_SetCount`. SET_COUNT changes the entity counter rather than a script parameter slot.
- new `mission.entity-delay` · JK2SP × 2, JK3SP × 2 · `Q3_SetDelayScriptTime`, `Q3_SetWait`. Alter wait or delayed-script timing on the entity independently of ICARUS WAIT.
- new `mission.model-playback` · JK2SP × 3, JK3SP × 3 · `Q3_SetDisableShaderAnims`, `Q3_SetLoopAnim`, `Q3_SetShaderAnim`. Enable or suppress shader playback and looping separately from explicit frame assignment.
- new `mission.damage-guards` · JK2SP × 9, JK3SP × 9 · `Q3_SetDismemberable`, `Q3_SetInvincible`, `Q3_SetVampire`. Apply script-driven vulnerability, dismemberment, impact, shield or vampire policies.
- new `mission.enemy-orders` · JK2SP × 6, JK3SP × 6 · `Q3_SetEnemy`, `Q3_SetLockedEnemy`, `Q3_SetNoTarget`. Assign, ignore or lock enemies and change actor scan and target permissions.
- new `mission.allegiance` · JK2SP × 2, JK3SP × 2 · `Q3_SetEnemyTeam`, `Q3_SetPlayerTeam`. Change the actor's own or hostile team through an ICARUS assignment.
- excluded · JK2SP × 1, JK3SP × 1 · `Q3_SetEvent`. The SP event-name switch retains only EV_BAD and default return. The former disintegration event case is commented out.
- supporting `npc.leader` · JK2SP × 2, JK3SP × 2 · `Q3_SetFollowDist`, `Q3_SetLeader`. Resolve scripted follow ownership and stand-off distance.
- new `mission.power-limits` · JK2SP × 4, JK3SP × 3 · `Q3_SetForcePowerLevel`, `Q3_SetNoAcrobatics`, `Q3_SetNoForce`, `Q3_SetNoMindTrick`. Set Force power ranks and restrictions on Force use, mind tricks or acrobatics.
- new `mission.actor-gravity` · JK2SP × 2, JK3SP × 2 · `Q3_SetFriction`, `Q3_SetGravity`. Override local friction or gravity for subsequent motion.
- new `world.usable-visibility` · JK2SP × 1, JK3SP × 1 · `Q3_SetFuncUsableVisible`. SetFuncUsableVisible controls display independently of the retry timer for restoring solid contents.
- new `world.activation-state` · JK2SP × 1, JK3SP × 1 · `Q3_SetInactive`. SET_INACTIVE changes the activation gate rather than forwarding a use request.
- new `world.player-use-gate` · JK2SP × 1, JK3SP × 1 · `Q3_SetPlayerUsable`. SET_PLAYER_USABLE changes whether direct player interaction is allowed.
- new `mission.interface` · JK2SP × 1, JK3SP × 1 · `Q3_SetInterface`. Set cg_drawStatus through the campaign interface command.
- new `mission.equip-item` · JK2SP × 1, JK3SP × 1 · `Q3_SetItem`. Grant a script-selected inventory item.
- new `mission.location-wait` · JK2SP × 1, JK3SP × 1 · `Q3_SetLocation`. Compare the current location and leave a pending task when the requested location has not been reached.
- new `mission.player-lock` · JK2SP × 2, JK3SP × 2 · `Q3_SetLockPlayerWeapons`, `Q3_SetPlayerLocked`. Restrict player command or weapon input during scripted control.
- new `mission.failure` · JK2SP × 2, JK3SP × 2 · `Q3_SetMissionFailed`, `Q3_SetStatusText`. Register the failure state and associated mission status message.
- new `mission.squad-permission` · JK2SP × 1 · `Q3_SetNoGroups`. Apply the Outcast SCF_NO_GROUPS flag without inferring the Academy Hazard troop controller.
- supporting `npc.specialist-troop` · JK3SP × 1 · `Q3_SetNoGroups`. Set the grouping flag consumed by specialized troop dispatch.
- new `mission.retarget` · JK2SP × 5, JK3SP × 5 · `Q3_SetPainTarget`, `Q3_SetTarget`, `Q3_SetTargetName`. Replace pain and removal recipients, trigger targets or lookup identity.
- new `mission.time-scale` · JK2SP × 1, JK3SP × 1 · `Q3_SetTimeScale`. Change the game time scale during scripted execution.
- new `mission.subtitle-policy` · JK2SP × 1, JK3SP × 1 · `Q3_SetUseSubtitles`. Override the actor subtitle policy before deciding whether to show a cue.
- supporting `mission.look` · JK2SP × 2, JK3SP × 2 · `Q3_SetViewTarget`, `Q3_SetWatchTarget`. Resolve view and watch targets during scripted actor control.
- supporting `mission.variables` · JK2SP × 7 · `Q3_FreeVariable`, `Q3_InitVariables`, `Q3_VariableDeclared`. Manage declared variables, typed string and vector storage and removal.
- supporting `mission.task-save` · JK2SP × 4 · `Q3_VariableLoadFloats`, `Q3_VariableLoadStrings`, `Q3_VariableSaveFloats`, `Q3_VariableSaveStrings`. Persist the campaign ICARUS variable tables. STL_ITERATE is the inlined table traversal.
- excluded · JK2SP × 2 · `STL_ITERATE@1`, `STL_ITERATE@2`. The index captured a loop macro inside variable save loops. It is not a separate callable definition.
- new `mission.ibi-decoding` · JK2SP × 33, JK3MP × 35, JK3SP × 39 · `CBlock`, `CBlockMember::SetData@3`, `~CBlock`. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch.
- new `mission.ibi-decoding` · JK2SP × 14, JK3MP × 14, JK3SP × 9 · `CBlockMember::ReadMember`, `CBlockStream::GetInteger`, `~CBlockStream`. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch.
- excluded · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CBlockMember::WriteMember`, `CBlockStream::WriteBlock`. Writing a standalone IBI stream is compiler output. Runtime sequence save uses its separate typed serializer.
- new `mission.ibi-decoding` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `WriteData`, `WriteDataPointer`. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch.
- new `mission.script-association` · JK3MP × 2 · `ICARUS_AssociateEnt`, `ICARUS_LinkEntity`. Bind a game entity to the interpreter and maintain its association on removal.
- new `mission.script-registry` · JK3MP × 8 · `ICARUS_GetIDForString`, `ICARUS_PrecacheEnt`, `ICARUS_SoundPrecache`. Register and retrieve compiled scripts and precache dependencies before execution. Actor-runner limits apply later.
- excluded · JK3MP × 1 · `Svcmd_ICARUS_f`. The server ICARUS console entry returns immediately.
- supporting `mission.task-save` · JK3SP × 15 · `CIcarus::AllocateSequences`, `CIcarus::LoadSequencers`, `CIcarus::SaveSignals`. Buffer script state and restore sequence IDs, owners and pending signals.
- new `mission.interpreter-lifetime` · JK3SP × 16 · `CIcarus::CIcarus`, `CIcarus::GetSequence@1`, `operator new`. Acquire, track and release interpreter instances, actor sequencers and sequence handles.
- new `mission.sequence-dispatch` · JK3SP × 2 · `CIcarus::Run`, `CIcarus::Update`. Start or update a registered program through the interpreter independently of map-trigger cooldowns.
- excluded · JK3SP × 7 · `STL_ITERATE@1`, `STL_ITERATE@4`, `STL_ITERATE@7`. The index captured a loop macro inside sequence lifecycle and save operations. It is not a separate callable definition.
- supporting `mission.signal` · JK3SP × 3 · `CIcarus::CheckSignal`, `CIcarus::ClearSignal`, `CIcarus::Signal`. Set, inspect and clear a named signal.
- supporting `mission.wait` · JK3SP × 2 · `CIcarus::Completed`, `CIcarus::IsRunning`. Inspect whether an owned sequence remains active or has completed.
- new `mission.interpreter-lifetime` · JK2SP × 10, JK3MP × 10 · `GetInterface`, `ICARUS_Instance::GetSequence@1`, `ICARUS_Instance::~ICARUS_Instance`. Acquire, track and release interpreter instances, actor sequencers and sequence handles.
- excluded · JK2SP × 7, JK3MP × 7 · `STL_ITERATE@1`, `STL_ITERATE@4`, `STL_ITERATE@7`. The index captured a loop macro inside sequence ownership and persistence. It is not a separate callable definition.
- supporting `mission.task-save` · JK2SP × 11 · `ICARUS_Instance::AllocateSequences`, `ICARUS_Instance::LoadSignals`, `ICARUS_Instance::SaveSignals`. Serialize and reconstruct the instance's sequence IDs, sequencers and signals. Server save entry points are stubs.
- excluded · JK3MP × 11 · `ICARUS_Instance::AllocateSequences`, `ICARUS_Instance::LoadSignals`, `ICARUS_Instance::SaveSignals`. The server save bridge is disabled. Save and load routines in the MP sequence and task graph have no working persistence consumer.
- supporting `mission.signal` · JK2SP × 3, JK3MP × 3 · `ICARUS_Instance::CheckSignal`, `ICARUS_Instance::ClearSignal`, `ICARUS_Instance::Signal`. Maintain signal state across commands.
- excluded · JK2SP × 1 · `Interface_Init`. The indexed Outcast interface initializer has no executable body.
- excluded · JK2SP × 17, JK3MP × 17 · `CInterpreter::AddVar`, `CInterpreter::LookAhead`, `GetTypes`. ICARUS source compiler setup and token lookahead are outside the compiled IBI runtime. The game build does not link Interpreter.cpp.
- excluded · JK2SP × 27, JK3MP × 27 · `CInterpreter::GetAffect`, `CInterpreter::GetIf`, `CInterpreter::GetWaitSignal`. These grammar actions compile variables, conditions and task structure to IBI. Runtime CSequencer reads those blocks separately.
- excluded · JK2SP × 13, JK3MP × 13 · `CInterpreter::GetFlush`, `CInterpreter::GetRemove`, `CInterpreter::GetUse`. These parser functions emit command blocks for the script compiler. CTaskManager owns the gameplay effects.
- new `mission.interpreter-lifetime` · JK3MP × 2 · `ICARUS_Free`, `ICARUS_Malloc`. Create the game interface and own interpreter context, sequence IDs, allocation and shutdown separately from entity runner activation.
- excluded · JK3MP × 2 · `AppendToSaveGame`, `ReadFromSaveGame`. The MP save bridge returns success without storing or reading data.
- excluded · JK3MP × 13 · `CGCam_Anything`, `CGCam_Pan`, `Q3_CameraPath`. The MP camera callbacks emit warnings, either directly or through CGCam_Anything.
- new `mission.script-registry` · JK3MP × 2 · `Interface_Init`, `Q3_ReadScript`. Register and retrieve compiled scripts and precache dependencies before execution. Actor-runner limits apply later.
- new `mission.text-display` · JK3MP × 1 · `Q3_CenterPrint`. Dispatch a script-requested server center print.
- new `mission.server-variables` · JK3MP × 5 · `Q3_CheckStringCounterIncrement`, `Q3_GetString`, `Q3_SetVar`. Propagate typed ICARUS values through the server register and game callback path. Campaign save restoration is separate.
- excluded · JK3MP × 1 · `Q3_DebugPrint`. Developer-only script diagnostics do not execute a task.
- new `mission.condition` · JK3MP × 1 · `Q3_Evaluate`. Evaluate server script conditions before the sequencer branches.
- supporting `mission.affect` · JK3MP × 1 · `Q3_GetEntityByName`. Resolve an entity by script identity on the server.
- supporting `mission.mover-tags` · JK3MP × 1 · `Q3_GetTag`. Forward a reference tag query to game code.
- supporting `mission.wait` · JK3MP × 2 · `Q3_GetTime`, `Q3_GetTimeScale`. Supply server simulation time and timescale for timed tasks.
- supporting `mission.named-kill` · JK3MP × 1 · `Q3_Kill`. Marshal scripted kill data to the server game receiver.
- new `mission.mover-interpolation` · JK3MP × 5 · `Q3_Lerp2Angles`, `Q3_Lerp2Origin`, `Q3_Lerp2Start`. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks.
- supporting `mission.roff` · JK3MP × 1 · `Q3_Play`. Forward the authored motion request to the server game callback.
- supporting `mission.named-removal` · JK3MP × 1 · `Q3_Remove`. Marshal named removal to server game code.
- new `mission.property-dispatch` · JK3MP × 1 · `Q3_Set`. SET resolves property and value operands and forwards the command to the game-side setter. Parameter slots are only one property family.
- new `mission.named-use` · JK3MP × 1 · `Q3_Use`. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. Touch gating is separate.
- new `mission.server-variables` · JK3MP × 10 · `Q3_DeclareVariable`, `Q3_InitVariables`, `Q3_VariableDeclared`. Propagate typed ICARUS values through the server register and game callback path. Campaign save restoration is separate.
- excluded · JK3MP × 4 · `Q3_VariableLoadFloats`, `Q3_VariableLoadStrings`, `Q3_VariableSaveFloats`, `Q3_VariableSaveStrings`. MP variable load and save hooks immediately return.
- new `mission.sequence-dispatch` · JK2SP × 26, JK3MP × 28, JK3SP × 28 · `CSequence::AddChild`, `CSequence::SetReturn`, `operator new`. Order commands in child sequences, route nested runs and restore the return sequence on completion.
- supporting `mission.task-save` · JK2SP × 3, JK3SP × 4 · `CSequence::Load`, `CSequence::LoadCommand`, `CSequence::Save`, `CSequence::SaveCommand`. Store command blocks and child references. The macro traversal writes child IDs rather than defining another task.
- excluded · JK2SP × 2, JK3SP × 3 · `STL_ITERATE@1`, `STL_ITERATE@2`, `STL_ITERATE@3`. The index captured a loop macro inside child sequence iteration. It is not a separate callable definition.
- excluded · JK3MP × 3 · `CSequence::Load`, `CSequence::Save`, `CSequence::SaveCommand`. The server save bridge is disabled. Save and load routines in the MP sequence and task graph have no working persistence consumer.
- excluded · JK3MP × 2 · `STL_ITERATE@1`, `STL_ITERATE@2`. The index captured a loop macro inside child sequence iteration. It is not a separate callable definition.
- supporting `mission.affect` · JK2SP × 3, JK3MP × 3, JK3SP × 3 · `CSequencer::AddAffect`, `CSequencer::CheckAffect`, `CSequencer::ParseAffect`. Apply a sequence to another entity and track pending cross-owner execution.
- new `mission.sequence-dispatch` · JK2SP × 26, JK3MP × 28, JK3SP × 27 · `CSequencer::AddSequence@1`, `CSequencer::Prime`, `operator new`. Order commands in child sequences, route nested runs and restore the return sequence on completion.
- new `mission.named-task` · JK2SP × 5, JK3MP × 5, JK3SP × 5 · `CSequencer::AddTaskSequence`, `CSequencer::CheckDo`, `CSequencer::ParseTask`. Resolve declared tasks by name and route DO callbacks through the selected sequence.
- new `mission.sequence-flush` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CSequencer::CheckFlush`. Process an explicit ID_FLUSH by dropping pending sequences. This can occur independently of campaign cinematic skip.
- new `mission.condition` · JK2SP × 4, JK3MP × 4, JK3SP × 4 · `CSequencer::CheckIf`, `CSequencer::EvaluateConditional`, `CSequencer::ParseElse`, `CSequencer::ParseIf`. Parse conditional branches, evaluate comparison results and select the alternative.
- new `mission.loop` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CSequencer::CheckLoop`, `CSequencer::ParseLoop`. Execute counted or indefinite script repetitions.
- new `mission.interrupt` · JK2SP × 2, JK3MP × 2, JK3SP × 2 · `CSequencer::Interrupt`, `CSequencer::Recall`. Recall the current task and preserve pending commands for resumed execution.
- excluded · JK2SP × 2, JK3SP × 3 · `STL_ITERATE@1`, `STL_ITERATE@2`, `STL_ITERATE@3`. The index captured a loop macro inside sequencer references. It is not a separate callable definition.
- excluded · JK3MP × 3 · `STL_ITERATE@1`, `STL_ITERATE@2`, `STL_ITERATE@3`. The index captured a loop macro inside sequencer references. It is not a separate callable definition.
- new `mission.task-dispatch` · JK2SP × 20, JK3MP × 20, JK3SP × 28 · `CTask::CTask`, `CTaskManager::Update`, `operator new@3`. Queue executable commands under their task IDs, run the current task and deliver its callback to the sequencer.
- new `mission.named-task` · JK2SP × 12, JK3MP × 12, JK3SP × 12 · `CTaskGroup::Add`, `CTaskManager::AddTaskGroup`, `SetParent`. Track task group membership, parentage and completion by GUID.
- supporting `mission.camera` · JK2SP × 1, JK3SP × 1 · `CTaskManager::Camera`. Decode camera commands and route them through the selected game interface.
- excluded · JK3MP × 1 · `CTaskManager::Camera`. The server camera task decodes commands but all MP camera callbacks report unsupported.
- supporting `mission.variables` · JK2SP × 6, JK3SP × 6 · `CTaskManager::Check`, `CTaskManager::Get`, `CTaskManager::GetVector`. Read typed task members and dispatch variable declaration or release.
- new `mission.server-variables` · JK3MP × 6 · `CTaskManager::Check`, `CTaskManager::Get`, `CTaskManager::GetVector`. Propagate typed ICARUS values through the server register and game callback path. Campaign save restoration is separate.
- excluded · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::Flush`. The task manager flush body returns success only. Sequence flushing is handled separately.
- supporting `mission.named-kill` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::Kill`. Resolve the named victim from the task operand before requesting a kill.
- supporting `mission.task-save` · JK2SP × 3, JK3SP × 3 · `CTaskManager::Load`, `CTaskManager::Save`, `CTaskManager::SaveCommand`. Restore the task queue and serialize command operands and task group IDs, including macro-based iteration.
- excluded · JK2SP × 4, JK3SP × 4 · `STL_ITERATE@1`, `STL_ITERATE@2`, `STL_ITERATE@3`, `STL_ITERATE@4`. The index captured a loop macro inside task and group traversal. It is not a separate callable definition.
- excluded · JK3MP × 3 · `CTaskManager::Load`, `CTaskManager::Save`, `CTaskManager::SaveCommand`. The server save bridge is disabled. Save and load routines in the MP sequence and task graph have no working persistence consumer.
- excluded · JK3MP × 4 · `STL_ITERATE@1`, `STL_ITERATE@2`, `STL_ITERATE@3`, `STL_ITERATE@4`. The index captured a loop macro inside task and group traversal. It is not a separate callable definition.
- new `mission.mover-interpolation` · JK2SP × 2, JK3SP × 2 · `CTaskManager::Move`, `CTaskManager::Rotate`. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks.
- new `mission.mover-interpolation` · JK3MP × 2 · `CTaskManager::Move`, `CTaskManager::Rotate`. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks.
- new `mission.text-display` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::Print`. Extract print text and dispatch to the game-side message handler.
- new `mission.interrupt` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::RecallTask`. Return a pending task to the sequencer for interruption recovery.
- supporting `mission.named-removal` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::Remove`. Issue removal for the named entity from the task operand.
- new `mission.property-dispatch` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::SetCommand`. SET resolves property and value operands and forwards the command to the game-side setter. Parameter slots are only one property family.
- new `mission.named-use` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `CTaskManager::Use`. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. Touch gating is separate.
- excluded · JK2SP × 69, JK3MP × 69 · `CCharToken::CCharToken`, `CIntToken::GetIntValue`, `CUserToken::~CUserToken`. Typed source tokens support textual script compilation. CBlockStream reads binary IBI operands at runtime without these token constructors.
- excluded · JK2SP × 40, JK3MP × 40 · `CDirectiveSymbol::CDirectiveSymbol`, `CSymbolLookup::GetChildAddress`, `operator()`. Directive symbols, keyword tables and token lookup structures belong to the unlinked tokenizer implementation.
- excluded · JK2SP × 63, JK3MP × 63 · `CParseBlock::CParseBlock`, `CParseMemory::NextChar`, `CParseToken::~CParseToken`. Source streams, macro definitions and character pushback feed the compiler tokenizer. The game builds consume compiled commands.
- excluded · JK2SP × 47, JK3MP × 47 · `CTokenizer::AddDefineSymbol`, `CTokenizer::HandleIdentifier`, `CTokenizer::~CTokenizer`. Source token scanning and lexical errors are absent from game runtime builds, which omit Tokenizer.cpp.
- excluded · JK2SP × 15, JK3MP × 15 · `CTokenizerHolderState::CTokenizerHolderState`, `CTokenizerState::Create`, `CTokenizerState::~CTokenizerState`. Compiler conditional directives and skipped source regions use these holder states, distinct from runtime IF and ELSE branches.

## Retail-first scope review

### Scope mission-actor-gait

**Apply scripted movement and yaw rates** · `mission.actor-gait`

ApplyScriptMoveSpeed is a rate consumer, not a destination.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetRunSpeed. Set authored run, walk and turn rates rather than issuing a new movement goal. `game/Q3_Interface.cpp:Q3_SetRunSpeed`, `game/Q3_Interface.cpp:Q3_SetWalkSpeed`, `game/Q3_Interface.cpp:Q3_SetYawSpeed`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetRunSpeed. Set authored run, walk and turn rates rather than issuing a new movement goal. `game/Q3_Interface.cpp:Q3_SetRunSpeed`, `game/Q3_Interface.cpp:Q3_SetWalkSpeed`, `game/Q3_Interface.cpp:Q3_SetYawSpeed`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetRunSpeed. Set authored run, walk and turn rates rather than issuing a new movement goal. `game/g_ICARUScb.c:Q3_SetRunSpeed`, `game/g_ICARUScb.c:Q3_SetWalkSpeed`, `game/g_ICARUScb.c:Q3_SetYawSpeed`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-gravity

**Override scripted gravity and friction** · `mission.actor-gravity`

Event_SetActor property handling is distinct from scripted jumps.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetFriction. Override local friction or gravity for subsequent motion. `game/Q3_Interface.cpp:Q3_SetFriction`, `game/Q3_Interface.cpp:Q3_SetGravity`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetFriction. Override local friction or gravity for subsequent motion. `game/Q3_Interface.cpp:Q3_SetFriction`, `game/Q3_Interface.cpp:Q3_SetGravity`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetGravity. Set gravity on a script-selected entity. `game/g_ICARUScb.c:Q3_SetGravity`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-heading

**Override actor heading or facing locks** · `mission.actor-heading`

Event_SetActor orientation differs from assigning a look entity.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAngles. Set actor facing, desired pitch or yaw and control facing locks independently of translation. `game/Q3_Interface.cpp:Q3_SetAngles`, `game/Q3_Interface.cpp:Q3_SetDPitch`, `game/Q3_Interface.cpp:Q3_SetDYaw`, `game/Q3_Interface.cpp:Q3_SetFaceMoveDir`, `game/Q3_Interface.cpp:Q3_SetLockAngle`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAngles. Set actor facing, desired pitch or yaw and control facing locks independently of translation. `game/Q3_Interface.cpp:Q3_SetAngles`, `game/Q3_Interface.cpp:Q3_SetDPitch`, `game/Q3_Interface.cpp:Q3_SetDYaw`, `game/Q3_Interface.cpp:Q3_SetFaceMoveDir`, `game/Q3_Interface.cpp:Q3_SetLockAngle`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAngles. Set actor facing, desired pitch or yaw and control facing locks independently of translation. `game/g_ICARUScb.c:Q3_SetAngles`, `game/g_ICARUScb.c:Q3_SetDPitch`, `game/g_ICARUScb.c:Q3_SetDYaw`, `game/g_ICARUScb.c:Q3_SetFaceMoveDir`, `game/g_ICARUScb.c:Q3_SetLockAngle`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-name

**Set the displayed actor name** · `mission.actor-name`

FindActorTarget resolves aliases independently of display text.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetFullName. Set the display name independently of targetname or script lookup. `game/Q3_Interface.cpp:Q3_SetFullName`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · excluded · CQuake3GameInterface::Set lacks SET_FULLNAME. NPC profile or spawn metadata is independent of the runtime Q3_SetFullName operation in Outcast and Academy MP.
- **JK3MP** · applies · g_ICARUScb.c Q3_SetFullName. Set the display name independently of targetname or script lookup. `game/g_ICARUScb.c:Q3_SetFullName`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-relocation

**Relocate an actor or postpone an occupied teleport** · `mission.actor-relocation`

Event_SetScriptOrigin writes a transform rather than navigating toward a goal.

- **JK2SP** · applies · Q3_Interface.cpp MoveOwner. Relocate to a specified position or another entity. `game/Q3_Interface.cpp:MoveOwner`, `game/Q3_Interface.cpp:Q3_SetCopyOrigin`, `game/Q3_Interface.cpp:Q3_SetOrigin`, `game/Q3_Interface.cpp:Q3_SetOriginOffset`, `game/Q3_Interface.cpp:Q3_SetTeleportDest`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp MoveOwner. Relocate to a specified position or another entity. `game/Q3_Interface.cpp:MoveOwner`, `game/Q3_Interface.cpp:Q3_SetCopyOrigin`, `game/Q3_Interface.cpp:Q3_SetOrigin`, `game/Q3_Interface.cpp:Q3_SetOriginOffset`, `game/Q3_Interface.cpp:Q3_SetTeleportDest`
- **JK3MP** · applies · g_ICARUScb.c MoveOwner. Relocate to a specified position or another entity. `game/g_ICARUScb.c:MoveOwner`, `game/g_ICARUScb.c:Q3_SetCopyOrigin`, `game/g_ICARUScb.c:Q3_SetOrigin`, `game/g_ICARUScb.c:Q3_SetOriginOffset`, `game/g_ICARUScb.c:Q3_SetTeleportDest`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-senses

**Change hearing and vision thresholds** · `mission.actor-senses`

ActorInFOV and CheckForEnemy consume perception inputs separately from alert ranking.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetEarshot. Write hearing, field-of-view, vigilance and sight thresholds used by NPC detection. `game/Q3_Interface.cpp:Q3_SetEarshot`, `game/Q3_Interface.cpp:Q3_SetHFOV`, `game/Q3_Interface.cpp:Q3_SetVFOV`, `game/Q3_Interface.cpp:Q3_SetVigilance`, `game/Q3_Interface.cpp:Q3_SetVisrange`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetEarshot. Write hearing, field-of-view, vigilance and sight thresholds used by NPC detection. `game/Q3_Interface.cpp:Q3_SetEarshot`, `game/Q3_Interface.cpp:Q3_SetHFOV`, `game/Q3_Interface.cpp:Q3_SetVFOV`, `game/Q3_Interface.cpp:Q3_SetVigilance`, `game/Q3_Interface.cpp:Q3_SetVisrange`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetEarshot. Write hearing, field-of-view, vigilance and sight thresholds used by NPC detection. `game/g_ICARUScb.c:Q3_SetEarshot`, `game/g_ICARUScb.c:Q3_SetHFOV`, `game/g_ICARUScb.c:Q3_SetVFOV`, `game/g_ICARUScb.c:Q3_SetVigilance`, `game/g_ICARUScb.c:Q3_SetVisrange`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-vitals

**Write current health and armor** · `mission.actor-vitals`

Event_SetActor updates vitals separately from lethal damage guards.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetArmor. Change current health or armor through script commands, separate from undying and threshold policy. `game/Q3_Interface.cpp:Q3_SetArmor`, `game/Q3_Interface.cpp:Q3_SetHealth`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetArmor. Change current health or armor through script commands, separate from undying and threshold policy. `game/Q3_Interface.cpp:Q3_SetArmor`, `game/Q3_Interface.cpp:Q3_SetHealth`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetArmor. Change current health or armor through script commands, separate from undying and threshold policy. `game/g_ICARUScb.c:Q3_SetArmor`, `game/g_ICARUScb.c:Q3_SetHealth`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-actor-width

**Resize a scripted actor hull** · `mission.actor-width`

SetActorWidth changes dimensions rather than enabling solidity.

- **JK2SP** · applies · Q3_Interface.cpp InflateOwner. Resize the hull through SET_WIDTH and retry expansion while occupied. `game/Q3_Interface.cpp:InflateOwner`, `game/Q3_Interface.cpp:Q3_SetWidth`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp InflateOwner. Resize the hull through SET_WIDTH and retry expansion while occupied. `game/Q3_Interface.cpp:InflateOwner`, `game/Q3_Interface.cpp:Q3_SetWidth`
- **JK3MP** · excluded · server callback warns that InflateOwner is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-aim-parameters

**Set aim, range or firing intervals** · `mission.aim-parameters`

Event_SetActor changes inputs before HasRifleShot checks clearance.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAim. Set weapon aim, shooting distance or shot spacing through the command interface. `game/Q3_Interface.cpp:Q3_SetAim`, `game/Q3_Interface.cpp:Q3_SetShootDist`, `game/Q3_Interface.cpp:Q3_SetShotSpacing`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAim. Set weapon aim, shooting distance or shot spacing through the command interface. `game/Q3_Interface.cpp:Q3_SetAim`, `game/Q3_Interface.cpp:Q3_SetShootDist`, `game/Q3_Interface.cpp:Q3_SetShotSpacing`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAim. Set weapon aim, shooting distance or shot spacing through the command interface. `game/g_ICARUScb.c:Q3_SetAim`, `game/g_ICARUScb.c:Q3_SetShootDist`, `game/g_ICARUScb.c:Q3_SetShotSpacing`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-allegiance

**Reassign player and enemy teams** · `mission.allegiance`

HostileEnemy consumes team state independently of explicit enemy assignment.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetEnemyTeam. Change the actor's own or hostile team through an ICARUS assignment. `game/Q3_Interface.cpp:Q3_SetEnemyTeam`, `game/Q3_Interface.cpp:Q3_SetPlayerTeam`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetEnemyTeam. Change the actor's own or hostile team through an ICARUS assignment. `game/Q3_Interface.cpp:Q3_SetEnemyTeam`, `game/Q3_Interface.cpp:Q3_SetPlayerTeam`
- **JK3MP** · excluded · server callback warns that Q3_SetEnemyTeam is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-animation-hold

**Extend a scripted animation hold** · `mission.animation-hold`

HoldAnimation owns duration apart from starting a clip.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAnimHoldTime. Extend or alter scripted animation hold time independently of animation selection. `game/Q3_Interface.cpp:Q3_SetAnimHoldTime`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAnimHoldTime. Extend or alter scripted animation hold time independently of animation selection. `game/Q3_Interface.cpp:Q3_SetAnimHoldTime`
- **JK3MP** · excluded · server callback warns that Q3_SetAnimHoldTime is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-animation-query

**Read active actor animations** · `mission.animation-query`

PlayAnimation selects clips and does not establish a script query.

- **JK2SP** · applies · Q3_Interface.cpp Q3_GetAnimBoth. Read active upper or lower animation state for script expressions. `game/Q3_Interface.cpp:Q3_GetAnimBoth`, `game/Q3_Interface.cpp:Q3_GetAnimLower`, `game/Q3_Interface.cpp:Q3_GetAnimUpper`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_GetAnimBoth. Read active upper or lower animation state for script expressions. `game/Q3_Interface.cpp:Q3_GetAnimBoth`, `game/Q3_Interface.cpp:Q3_GetAnimLower`, `game/Q3_Interface.cpp:Q3_GetAnimUpper`
- **JK3MP** · applies · g_ICARUScb.c Q3_GetAnimBoth. Read active upper or lower animation state for script expressions. `game/g_ICARUScb.c:Q3_GetAnimBoth`, `game/g_ICARUScb.c:Q3_GetAnimLower`, `game/g_ICARUScb.c:Q3_GetAnimUpper`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-area-portal

**Control area portal adjustment** · `mission.area-portal`

PropertyEvents handles brush state separately from renderer portal linkage.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAdjustAreaPortals. Set scripted area portal adjustment policy. `game/Q3_Interface.cpp:Q3_SetAdjustAreaPortals`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAdjustAreaPortals. Set scripted area portal adjustment policy. `game/Q3_Interface.cpp:Q3_SetAdjustAreaPortals`
- **JK3MP** · excluded · server callback warns that Q3_SetAdjustAreaPortals is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-attack-callback

**Fire the attack behavior slot on attack input** · `mission.attack-callback`

ActivateBehaviorSlot is distinct from weapon admission and confirmed hits.

- **JK2SP** · applies · NPC_CheckAttackScript dispatches BSET_ATTACK on BUTTON_ATTACK. `game/NPC.cpp:NPC_CheckAttackScript`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · NPC_CheckAttackScript dispatches BSET_ATTACK on BUTTON_ATTACK. `game/NPC.cpp:NPC_CheckAttackScript`
- **JK3MP** · applies · NPC_CheckAttackScript dispatches BSET_ATTACK on BUTTON_ATTACK. `game/NPC.c:NPC_CheckAttackScript`

Discovery evidence in [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope mission-autosave

**Request a checkpoint on target use** · `mission.autosave`

ScriptRunner activation is separate from writing a campaign save.

- **JK2SP** · applies · g_target.cpp SP_target_autosave. Request a campaign checkpoint from a used target. `game/g_target.cpp:SP_target_autosave`, `game/g_target.cpp:target_autosave_use`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · g_target.cpp SP_target_autosave. Request a campaign checkpoint from a used target. `game/g_target.cpp:SP_target_autosave`, `game/g_target.cpp:target_autosave_use`
- **JK3MP** · excluded · multiplayer round state does not use this campaign progression decision.

Discovery evidence in [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope mission-camera-ownership

**Transfer view control to a cinematic camera** · `mission.camera-ownership`

SecurityViewCamera owns private use views, not general cinematic takeover.

- **JK2SP** · applies · cg_camera.cpp CGCam_Init. Initialize camera state and transfer active view control when cinematics begin or end. `cgame/cg_camera.cpp:CGCam_Init`, `cgame/cg_camera.cpp:CMD_CGCam_Disable`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · cg_camera.cpp CGCam_Init. Initialize camera state and transfer active view control when cinematics begin or end. `cgame/cg_camera.cpp:CGCam_Init`, `cgame/cg_camera.cpp:CMD_CGCam_Disable`, `game/Q3_Interface.cpp:CQuake3GameInterface::CameraDisable`, `game/Q3_Interface.cpp:CQuake3GameInterface::CameraEnable`
- **JK3MP** · excluded · the MP camera bridge warns rather than executing campaign cinematic commands.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-camera-roll

**Apply camera roll** · `mission.camera-roll`

Camera pan and follow do not establish roll interpolation.

- **JK2SP** · applies · cg_camera.cpp CGCam_Roll. Change scripted roll independently of position and pan. `cgame/cg_camera.cpp:CGCam_Roll`, `cgame/cg_camera.cpp:CGCam_SetRoll`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · cg_camera.cpp CGCam_Roll. Change scripted roll independently of position and pan. `cgame/cg_camera.cpp:CGCam_Roll`, `cgame/cg_camera.cpp:CGCam_SetRoll`, `game/Q3_Interface.cpp:CQuake3GameInterface::CameraRoll`
- **JK3MP** · excluded · server callback warns that CGCam_Roll is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-camera-smoothing

**Smooth camera movement over a timed interval** · `mission.camera-smoothing`

Following the subject and smoothing the resulting trajectory are independent.

- **JK2SP** · applies · cg_camera.cpp CGCam_UpdateSmooth. Filter camera movement over the requested smoothing interval. `cgame/cg_camera.cpp:CGCam_UpdateSmooth`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · cg_camera.cpp CGCam_UpdateSmooth. Filter camera movement over the requested smoothing interval. `cgame/cg_camera.cpp:CGCam_UpdateSmooth`
- **JK3MP** · excluded · the MP camera bridge warns rather than executing campaign cinematic commands.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-camera-zoom

**Zoom the cinematic camera** · `mission.camera-zoom`

Camera lens changes are independent of scripted position and pan.

- **JK2SP** · applies · cg_camera.cpp CGCam_SetFOV. Change scripted field of view, including accelerated zoom and direct FOV updates. `cgame/cg_camera.cpp:CGCam_SetFOV`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · cg_camera.cpp CGCam_Zoom2. Change scripted field of view, including accelerated zoom and direct FOV updates. `cgame/cg_camera.cpp:CGCam_SetFOV`, `cgame/cg_camera.cpp:CGCam_Zoom2`, `cgame/cg_camera.cpp:CGCam_ZoomAccel`, `game/Q3_Interface.cpp:CQuake3GameInterface::CameraZoom`
- **JK3MP** · excluded · the MP camera bridge warns rather than executing campaign cinematic commands.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-cleanup-damage

**Remove lingering damaging entities** · `mission.cleanup-damage`

Event_RemoveNamedTarget addresses a name rather than a damage class.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetCleanDamagingEnts. Remove existing threats at a scripted cleanup boundary. `game/Q3_Interface.cpp:Q3_SetCleanDamagingEnts`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetCleanDamagingEnts. Remove existing threats at a scripted cleanup boundary. `game/Q3_Interface.cpp:Q3_SetCleanDamagingEnts`
- **JK3MP** · excluded · server callback warns that Q3_SetCleanDamagingEnts is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-condition

**Select a conditional ICARUS branch** · `mission.condition`

Event_TestFloatVar handles one predicate, not all branch types.

- **JK2SP** · applies · Sequencer.cpp ParseIf. Parse conditional branches, evaluate comparison results and select the alternative. `game/Q3_Interface.cpp:Q3_Evaluate`, `icarus/Sequencer.cpp:CSequencer::CheckIf`, `icarus/Sequencer.cpp:CSequencer::EvaluateConditional`, `icarus/Sequencer.cpp:CSequencer::ParseElse`, `icarus/Sequencer.cpp:CSequencer::ParseIf`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp ParseIf. Parse conditional branches, evaluate comparison results and select the alternative. `game/Q3_Interface.cpp:CQuake3GameInterface::Evaluate`, `icarus/Sequencer.cpp:CSequencer::CheckIf`, `icarus/Sequencer.cpp:CSequencer::EvaluateConditional`, `icarus/Sequencer.cpp:CSequencer::ParseElse`, `icarus/Sequencer.cpp:CSequencer::ParseIf`
- **JK3MP** · applies · Sequencer.cpp ParseIf. Parse conditional branches, evaluate comparison results and select the alternative. `icarus/Q3_Interface.cpp:Q3_Evaluate`, `icarus/Sequencer.cpp:CSequencer::CheckIf`, `icarus/Sequencer.cpp:CSequencer::EvaluateConditional`, `icarus/Sequencer.cpp:CSequencer::ParseElse`, `icarus/Sequencer.cpp:CSequencer::ParseIf`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-damage-guards

**Set actor damage permissions** · `mission.damage-guards`

Event_SetActor supplies flags beyond the existing undying and knockback outcomes.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetDismemberable. Apply script-driven vulnerability, dismemberment, impact, shield or vampire policies. `game/Q3_Interface.cpp:Q3_SetDismemberable`, `game/Q3_Interface.cpp:Q3_SetDmgByHeavyWeapOnly`, `game/Q3_Interface.cpp:Q3_SetForceInvincible`, `game/Q3_Interface.cpp:Q3_SetIgnorePain`, `game/Q3_Interface.cpp:Q3_SetInvincible`, `game/Q3_Interface.cpp:Q3_SetNoImpactDamage`, `game/Q3_Interface.cpp:Q3_SetShielded`, `game/Q3_Interface.cpp:Q3_SetShields`, `game/Q3_Interface.cpp:Q3_SetVampire`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetDismemberable. Apply script-driven vulnerability, dismemberment, impact, shield or vampire policies. `game/Q3_Interface.cpp:Q3_SetDismemberable`, `game/Q3_Interface.cpp:Q3_SetDmgByHeavyWeapOnly`, `game/Q3_Interface.cpp:Q3_SetForceInvincible`, `game/Q3_Interface.cpp:Q3_SetIgnorePain`, `game/Q3_Interface.cpp:Q3_SetInvincible`, `game/Q3_Interface.cpp:Q3_SetNoImpactDamage`, `game/Q3_Interface.cpp:Q3_SetShielded`, `game/Q3_Interface.cpp:Q3_SetShields`, `game/Q3_Interface.cpp:Q3_SetVampire`
- **JK3MP** · applies · game-side damage flags in g_ICARUScb. Warning-only shield and vampire setters do not count. `game/g_ICARUScb.c:Q3_SetIgnorePain`, `game/g_ICARUScb.c:Q3_SetInvincible`, `game/g_ICARUScb.c:Q3_SetNoFallToDeath`, `game/g_ICARUScb.c:Q3_SetNoKnockback`, `game/g_ICARUScb.c:Q3_SetUndying`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-enemy-orders

**Set enemy locks and attention permissions** · `mission.enemy-orders`

Event_SetNamedEnemy and CheckForEnemy separate script policy from acquisition.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetEnemy. Assign, ignore or lock enemies and change actor scan and target permissions. `game/Q3_Interface.cpp:Q3_SetEnemy`, `game/Q3_Interface.cpp:Q3_SetIgnoreAlerts`, `game/Q3_Interface.cpp:Q3_SetIgnoreEnemies`, `game/Q3_Interface.cpp:Q3_SetLockedEnemy`, `game/Q3_Interface.cpp:Q3_SetLookForEnemies`, `game/Q3_Interface.cpp:Q3_SetNoTarget`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetEnemy. Assign, ignore or lock enemies and change actor scan and target permissions. `game/Q3_Interface.cpp:Q3_SetEnemy`, `game/Q3_Interface.cpp:Q3_SetIgnoreAlerts`, `game/Q3_Interface.cpp:Q3_SetIgnoreEnemies`, `game/Q3_Interface.cpp:Q3_SetLockedEnemy`, `game/Q3_Interface.cpp:Q3_SetLookForEnemies`, `game/Q3_Interface.cpp:Q3_SetNoTarget`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetEnemy. Assign a target or change perception and targeting permissions. `game/g_ICARUScb.c:Q3_SetEnemy`, `game/g_ICARUScb.c:Q3_SetIgnoreAlerts`, `game/g_ICARUScb.c:Q3_SetLookForEnemies`, `game/g_ICARUScb.c:Q3_SetNoTarget`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-entity-count

**Change an entity counter** · `mission.entity-count`

Event_GetWaitParm handles parameter slots independently of entity counts.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetCount. SET_COUNT changes the entity counter rather than a script parameter slot. `game/Q3_Interface.cpp:Q3_SetCount`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetCount. SET_COUNT changes the entity counter rather than a script parameter slot. `game/Q3_Interface.cpp:Q3_SetCount`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetCount. SET_COUNT changes the entity counter rather than a script parameter slot. `game/g_ICARUScb.c:Q3_SetCount`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-entity-delay

**Retune entity waits and delayed scripts** · `mission.entity-delay`

ScriptRunner cooldown differs from changing authored timing fields.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetDelayScriptTime. Alter wait or delayed-script timing on the entity independently of ICARUS WAIT. `game/Q3_Interface.cpp:Q3_SetDelayScriptTime`, `game/Q3_Interface.cpp:Q3_SetWait`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetDelayScriptTime. Alter wait or delayed-script timing on the entity independently of ICARUS WAIT. `game/Q3_Interface.cpp:Q3_SetDelayScriptTime`, `game/Q3_Interface.cpp:Q3_SetWait`
- **JK3MP** · applies · Q3_SetWait changes entity wait. Delayed script timing is not established. `game/g_ICARUScb.c:Q3_SetWait`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-equip-item

**Give inventory through a script** · `mission.equip-item`

idPlayer::Event_SetActor is the player property boundary, separate from weapon switching.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetItem. Grant a script-selected inventory item. `game/Q3_Interface.cpp:Q3_SetItem`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetItem. Grant a script-selected inventory item. `game/Q3_Interface.cpp:Q3_SetItem`
- **JK3MP** · excluded · server callback warns that Q3_SetItem is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-equip-weapon

**Change equipment through a script** · `mission.equip-weapon`

EquipBlaster changes carried equipment independently of weapon recovery.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetWeapon. Translate requested campaign weapon identifiers before changing an actor's equipment. `game/Q3_Interface.cpp:Q3_SetWeapon`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp G_SetWeapon. Translate requested campaign weapon identifiers before changing an actor's equipment. `game/Q3_Interface.cpp:G_SetWeapon`, `game/Q3_Interface.cpp:Q3_SetWeapon`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetWeapon. Equip an actor through a script-driven weapon assignment. `game/g_ICARUScb.c:Q3_SetWeapon`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-face-expression

**Drive a scripted facial expression** · `mission.face-expression`

UpdateFace owns facial playback apart from dialogue timing.

- **JK2SP** · applies · Q3_Interface.cpp Q3_Face. Request an actor-specific facial expression and hold. `game/Q3_Interface.cpp:Q3_Face`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_Face. Request an actor-specific facial expression and hold. `game/Q3_Interface.cpp:Q3_Face`
- **JK3MP** · excluded · server callback warns that Q3_Face is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-failure

**Fail a mission and choose status text** · `mission.failure`

SetObjective covers individual goals separately from terminal mission status.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetMissionFailed. Register the failure state and associated mission status message. `game/Q3_Interface.cpp:Q3_SetMissionFailed`, `game/Q3_Interface.cpp:Q3_SetStatusText`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetMissionFailed. Register the failure state and associated mission status message. `game/Q3_Interface.cpp:Q3_SetMissionFailed`, `game/Q3_Interface.cpp:Q3_SetStatusText`
- **JK3MP** · excluded · multiplayer round state does not use this campaign progression decision.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-fire-policy

**Override firing permissions and fire mode** · `mission.fire-policy`

Event_SetActor and SetAlternateFire precede executing a weapon attack.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAltFire. Select alternate or forced fire and independent fire or targeting restrictions. `game/Q3_Interface.cpp:Q3_SetAltFire`, `game/Q3_Interface.cpp:Q3_SetDontFire`, `game/Q3_Interface.cpp:Q3_SetDontShoot`, `game/Q3_Interface.cpp:Q3_SetFireWeapon`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAltFire. Select alternate or forced fire and independent fire or targeting restrictions. `game/Q3_Interface.cpp:Q3_SetAltFire`, `game/Q3_Interface.cpp:Q3_SetDontFire`, `game/Q3_Interface.cpp:Q3_SetDontShoot`, `game/Q3_Interface.cpp:Q3_SetFireWeapon`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAltFire. Set fire mode, forced shooting and restrictions on firing or being shot. `game/g_ICARUScb.c:Q3_SetAltFire`, `game/g_ICARUScb.c:Q3_SetDontFire`, `game/g_ICARUScb.c:Q3_SetDontShoot`, `game/g_ICARUScb.c:Q3_SetFireWeapon`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-freeze

**Freeze or resume an ICARUS owner** · `mission.freeze`

ScriptRunner scheduling is distinct from suspending one interpreter context.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetICARUSFreeze. Inspect or change the execution freeze state of an ICARUS owner. `game/Q3_Interface.cpp:Q3_SetICARUSFreeze`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp IsFrozen. Inspect or change the execution freeze state of an ICARUS owner. `game/Q3_Interface.cpp:CQuake3GameInterface::IsFrozen`, `game/Q3_Interface.cpp:Q3_SetICARUSFreeze`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetICARUSFreeze. Suspend and resume a named script owner. `game/g_ICARUScb.c:Q3_SetICARUSFreeze`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-hand-props

**Attach or remove hand props** · `mission.hand-props`

Event_SetActor prop handling differs from equipped combat weapons.

- **JK2SP** · applies · Q3_Interface.cpp Q3_AddLHandModel. Add or remove a model on the actor's left or right hand. `game/Q3_Interface.cpp:Q3_AddLHandModel`, `game/Q3_Interface.cpp:Q3_AddRHandModel`, `game/Q3_Interface.cpp:Q3_RemoveLHandModel`, `game/Q3_Interface.cpp:Q3_RemoveRHandModel`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_AddLHandModel. Add or remove a model on the actor's left or right hand. `game/Q3_Interface.cpp:Q3_AddLHandModel`, `game/Q3_Interface.cpp:Q3_AddRHandModel`, `game/Q3_Interface.cpp:Q3_RemoveLHandModel`, `game/Q3_Interface.cpp:Q3_RemoveRHandModel`
- **JK3MP** · excluded · server callback warns that Q3_AddLHandModel is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-ibi-decoding

**Decode typed IBI blocks** · `mission.ibi-decoding`

Q3Icarus translates compiled inputs before Q4 executes any script.

- **JK2SP** · applies · BlockStream.cpp ReadBlock. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch. `icarus/BlockStream.cpp:CBlock::AddMember`, `icarus/BlockStream.cpp:CBlock::CBlock`, `icarus/BlockStream.cpp:CBlock::Create`, `icarus/BlockStream.cpp:CBlock::Duplicate`, `icarus/BlockStream.cpp:CBlock::Free`, `icarus/BlockStream.cpp:CBlock::GetMember`, `icarus/BlockStream.cpp:CBlock::GetMemberData`, `icarus/BlockStream.cpp:CBlock::Init`, `icarus/BlockStream.cpp:CBlock::Write@1`, `icarus/BlockStream.cpp:CBlock::Write@2`, `icarus/BlockStream.cpp:CBlock::Write@3`, `icarus/BlockStream.cpp:CBlock::Write@4`, `icarus/BlockStream.cpp:CBlock::Write@5`, `icarus/BlockStream.cpp:CBlock::~CBlock`, `icarus/BlockStream.cpp:CBlockMember::CBlockMember`, `icarus/BlockStream.cpp:CBlockMember::Duplicate`, `icarus/BlockStream.cpp:CBlockMember::Free`, `icarus/BlockStream.cpp:CBlockMember::GetInfo`, `icarus/BlockStream.cpp:CBlockMember::ReadMember`, `icarus/BlockStream.cpp:CBlockMember::SetData@1`, `icarus/BlockStream.cpp:CBlockMember::SetData@2`, `icarus/BlockStream.cpp:CBlockMember::SetData@3`, `icarus/BlockStream.cpp:CBlockMember::~CBlockMember`, `icarus/BlockStream.cpp:CBlockStream::BlockAvailable`, `icarus/BlockStream.cpp:CBlockStream::CBlockStream`, `icarus/BlockStream.cpp:CBlockStream::Create`, `icarus/BlockStream.cpp:CBlockStream::Free`, `icarus/BlockStream.cpp:CBlockStream::GetChar`, `icarus/BlockStream.cpp:CBlockStream::GetFloat`, `icarus/BlockStream.cpp:CBlockStream::GetInteger`, `icarus/BlockStream.cpp:CBlockStream::GetLong`, `icarus/BlockStream.cpp:CBlockStream::GetUnsignedInteger`, `icarus/BlockStream.cpp:CBlockStream::Init`, `icarus/BlockStream.cpp:CBlockStream::Open`, `icarus/BlockStream.cpp:CBlockStream::ReadBlock`, `icarus/BlockStream.cpp:CBlockStream::~CBlockStream`, `icarus/blockstream.h:GetBlockID`, `icarus/blockstream.h:GetData`, `icarus/blockstream.h:GetFlags`, `icarus/blockstream.h:GetID`, `icarus/blockstream.h:GetNumMembers`, `icarus/blockstream.h:GetSize`, `icarus/blockstream.h:HasFlag`, `icarus/blockstream.h:SetFlag`, `icarus/blockstream.h:SetFlags`, `icarus/blockstream.h:SetID`, `icarus/blockstream.h:SetSize`, `icarus/blockstream.h:WriteData`, `icarus/blockstream.h:WriteDataPointer`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · BlockStream.cpp ReadBlock. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch. `icarus/BlockStream.cpp:CBlock::AddMember`, `icarus/BlockStream.cpp:CBlock::Create`, `icarus/BlockStream.cpp:CBlock::Duplicate`, `icarus/BlockStream.cpp:CBlock::Free`, `icarus/BlockStream.cpp:CBlock::GetMember`, `icarus/BlockStream.cpp:CBlock::GetMemberData`, `icarus/BlockStream.cpp:CBlock::Init`, `icarus/BlockStream.cpp:CBlock::Write@1`, `icarus/BlockStream.cpp:CBlock::Write@2`, `icarus/BlockStream.cpp:CBlock::Write@3`, `icarus/BlockStream.cpp:CBlock::Write@4`, `icarus/BlockStream.cpp:CBlock::Write@5`, `icarus/BlockStream.cpp:CBlockMember::CBlockMember`, `icarus/BlockStream.cpp:CBlockMember::Duplicate`, `icarus/BlockStream.cpp:CBlockMember::Free`, `icarus/BlockStream.cpp:CBlockMember::GetInfo`, `icarus/BlockStream.cpp:CBlockMember::ReadMember`, `icarus/BlockStream.cpp:CBlockMember::SetData@1`, `icarus/BlockStream.cpp:CBlockMember::SetData@2`, `icarus/BlockStream.cpp:CBlockMember::SetData@3`, `icarus/BlockStream.cpp:CBlockMember::~CBlockMember`, `icarus/BlockStream.cpp:CBlockStream::BlockAvailable`, `icarus/BlockStream.cpp:CBlockStream::Create`, `icarus/BlockStream.cpp:CBlockStream::Free`, `icarus/BlockStream.cpp:CBlockStream::Init`, `icarus/BlockStream.cpp:CBlockStream::Open`, `icarus/BlockStream.cpp:CBlockStream::ReadBlock`, `icarus/blockstream.h:CBlock`, `icarus/blockstream.h:CBlockStream`, `icarus/blockstream.h:GetBlockID`, `icarus/blockstream.h:GetData`, `icarus/blockstream.h:GetFlags`, `icarus/blockstream.h:GetID`, `icarus/blockstream.h:GetNumMembers`, `icarus/blockstream.h:GetSize`, `icarus/blockstream.h:HasFlag`, `icarus/blockstream.h:SetFlag`, `icarus/blockstream.h:SetFlags`, `icarus/blockstream.h:SetID`, `icarus/blockstream.h:SetSize`, `icarus/blockstream.h:WriteData`, `icarus/blockstream.h:WriteDataPointer`, `icarus/blockstream.h:operator delete@1`, `icarus/blockstream.h:operator delete@2`, `icarus/blockstream.h:operator delete@3`, `icarus/blockstream.h:operator new@1`, `icarus/blockstream.h:operator new@2`, `icarus/blockstream.h:operator new@3`, `icarus/blockstream.h:~CBlock`, `icarus/blockstream.h:~CBlockStream`
- **JK3MP** · applies · BlockStream.cpp ReadBlock. Read the compiled IBI stream and own decoded typed command blocks, member payloads and flags for sequence dispatch. `icarus/BlockStream.cpp:CBlock::AddMember`, `icarus/BlockStream.cpp:CBlock::CBlock`, `icarus/BlockStream.cpp:CBlock::Create`, `icarus/BlockStream.cpp:CBlock::Duplicate`, `icarus/BlockStream.cpp:CBlock::Free`, `icarus/BlockStream.cpp:CBlock::GetMember`, `icarus/BlockStream.cpp:CBlock::GetMemberData`, `icarus/BlockStream.cpp:CBlock::Init`, `icarus/BlockStream.cpp:CBlock::Write@1`, `icarus/BlockStream.cpp:CBlock::Write@2`, `icarus/BlockStream.cpp:CBlock::Write@3`, `icarus/BlockStream.cpp:CBlock::Write@4`, `icarus/BlockStream.cpp:CBlock::Write@5`, `icarus/BlockStream.cpp:CBlock::~CBlock`, `icarus/BlockStream.cpp:CBlockMember::CBlockMember`, `icarus/BlockStream.cpp:CBlockMember::Duplicate`, `icarus/BlockStream.cpp:CBlockMember::Free`, `icarus/BlockStream.cpp:CBlockMember::GetInfo`, `icarus/BlockStream.cpp:CBlockMember::ReadMember`, `icarus/BlockStream.cpp:CBlockMember::SetData@1`, `icarus/BlockStream.cpp:CBlockMember::SetData@2`, `icarus/BlockStream.cpp:CBlockMember::SetData@3`, `icarus/BlockStream.cpp:CBlockMember::~CBlockMember`, `icarus/BlockStream.cpp:CBlockStream::BlockAvailable`, `icarus/BlockStream.cpp:CBlockStream::CBlockStream`, `icarus/BlockStream.cpp:CBlockStream::Create`, `icarus/BlockStream.cpp:CBlockStream::Free`, `icarus/BlockStream.cpp:CBlockStream::GetChar`, `icarus/BlockStream.cpp:CBlockStream::GetFloat`, `icarus/BlockStream.cpp:CBlockStream::GetInteger`, `icarus/BlockStream.cpp:CBlockStream::GetLong`, `icarus/BlockStream.cpp:CBlockStream::GetUnsignedInteger`, `icarus/BlockStream.cpp:CBlockStream::Init`, `icarus/BlockStream.cpp:CBlockStream::Open`, `icarus/BlockStream.cpp:CBlockStream::ReadBlock`, `icarus/BlockStream.cpp:CBlockStream::~CBlockStream`, `icarus/blockstream.h:GetBlockID`, `icarus/blockstream.h:GetData`, `icarus/blockstream.h:GetFlags`, `icarus/blockstream.h:GetID`, `icarus/blockstream.h:GetNumMembers`, `icarus/blockstream.h:GetSize`, `icarus/blockstream.h:HasFlag`, `icarus/blockstream.h:SetFlag`, `icarus/blockstream.h:SetFlags`, `icarus/blockstream.h:SetID`, `icarus/blockstream.h:SetSize`, `icarus/blockstream.h:WriteData`, `icarus/blockstream.h:WriteDataPointer`, `icarus/blockstream.h:operator delete`, `icarus/blockstream.h:operator new`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-interface

**Toggle scripted interface visibility** · `mission.interface`

Campaign drawing is independent of script-requested HUD suppression.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetInterface. Set cg_drawStatus through the campaign interface command. `game/Q3_Interface.cpp:Q3_SetInterface`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetInterface. Set cg_drawStatus through the campaign interface command. `game/Q3_Interface.cpp:Q3_SetInterface`
- **JK3MP** · excluded · server callback warns that Q3_SetInterface is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-interpreter-lifetime

**Manage interpreter contexts and handles** · `mission.interpreter-lifetime`

Q4 script threads replace retail interpreter lifetimes, separate from IBI decoding.

- **JK2SP** · applies · Instance.cpp GetSequence. Acquire, track and release interpreter instances, actor sequencers and sequence handles. `game/Q3_Interface.cpp:ICARUS_Free`, `game/Q3_Interface.cpp:ICARUS_Malloc`, `game/Q3_Interface.cpp:Interface_Init`, `icarus/Instance.cpp:ICARUS_Instance::Delete`, `icarus/Instance.cpp:ICARUS_Instance::DeleteSequence`, `icarus/Instance.cpp:ICARUS_Instance::DeleteSequencer`, `icarus/Instance.cpp:ICARUS_Instance::Free`, `icarus/Instance.cpp:ICARUS_Instance::GetSequence@1`, `icarus/Instance.cpp:ICARUS_Instance::GetSequence@2`, `icarus/Instance.cpp:ICARUS_Instance::GetSequencer`, `icarus/Instance.cpp:ICARUS_Instance::ICARUS_Instance`, `icarus/Instance.cpp:ICARUS_Instance::~ICARUS_Instance`, `icarus/instance.h:GetInterface`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · IcarusImplementation.cpp GetSequence. Acquire, track and release interpreter instances, actor sequencers and sequence handles. `game/Q3_Interface.cpp:CQuake3GameInterface::CQuake3GameInterface`, `game/Q3_Interface.cpp:CQuake3GameInterface::CreateIcarus`, `game/Q3_Interface.cpp:CQuake3GameInterface::Free`, `game/Q3_Interface.cpp:CQuake3GameInterface::GetFlavor`, `game/Q3_Interface.cpp:CQuake3GameInterface::LinkGame`, `game/Q3_Interface.cpp:CQuake3GameInterface::Malloc`, `game/Q3_Interface.cpp:CQuake3GameInterface::MaxFloat`, `game/Q3_Interface.cpp:CQuake3GameInterface::~CQuake3GameInterface`, `game/Q3_Interface.cpp:IGameInterface::Destroy`, `game/Q3_Interface.cpp:IGameInterface::GetGame`, `game/Q3_Interface.cpp:IGameInterface::~IGameInterface`, `icarus/IcarusImplementation.cpp:CIcarus::CIcarus`, `icarus/IcarusImplementation.cpp:CIcarus::Delete`, `icarus/IcarusImplementation.cpp:CIcarus::DeleteIcarusID`, `icarus/IcarusImplementation.cpp:CIcarus::DeleteSequence`, `icarus/IcarusImplementation.cpp:CIcarus::FindSequencer`, `icarus/IcarusImplementation.cpp:CIcarus::Free`, `icarus/IcarusImplementation.cpp:CIcarus::GetFlavor`, `icarus/IcarusImplementation.cpp:CIcarus::GetIcarusID`, `icarus/IcarusImplementation.cpp:CIcarus::GetSequence@1`, `icarus/IcarusImplementation.cpp:CIcarus::GetSequence@2`, `icarus/IcarusImplementation.cpp:CIcarus::Precache`, `icarus/IcarusImplementation.cpp:CIcarus::~CIcarus`, `icarus/IcarusImplementation.cpp:IIcarusInterface::DestroyIcarus`, `icarus/IcarusImplementation.cpp:IIcarusInterface::~IIcarusInterface`, `icarus/IcarusImplementation.h:operator delete`, `icarus/IcarusImplementation.h:operator new`
- **JK3MP** · applies · Instance.cpp GetSequence. Acquire, track and release interpreter instances, actor sequencers and sequence handles. `icarus/Instance.cpp:ICARUS_Instance::Delete`, `icarus/Instance.cpp:ICARUS_Instance::DeleteSequence`, `icarus/Instance.cpp:ICARUS_Instance::DeleteSequencer`, `icarus/Instance.cpp:ICARUS_Instance::Free`, `icarus/Instance.cpp:ICARUS_Instance::GetSequence@1`, `icarus/Instance.cpp:ICARUS_Instance::GetSequence@2`, `icarus/Instance.cpp:ICARUS_Instance::GetSequencer`, `icarus/Instance.cpp:ICARUS_Instance::ICARUS_Instance`, `icarus/Instance.cpp:ICARUS_Instance::~ICARUS_Instance`, `icarus/Memory.cpp:ICARUS_Free`, `icarus/Memory.cpp:ICARUS_Malloc`, `icarus/instance.h:GetInterface`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-interrupt

**Recall an interrupted task** · `mission.interrupt`

FlushActorCallbacks alone cannot establish resumable task recall.

- **JK2SP** · applies · Sequencer.cpp Recall. Recall the current task and preserve pending commands for resumed execution. `icarus/Sequencer.cpp:CSequencer::Interrupt`, `icarus/Sequencer.cpp:CSequencer::Recall`, `icarus/TaskManager.cpp:CTaskManager::RecallTask`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp Recall. Recall the current task and preserve pending commands for resumed execution. `icarus/Sequencer.cpp:CSequencer::Interrupt`, `icarus/Sequencer.cpp:CSequencer::Recall`, `icarus/TaskManager.cpp:CTaskManager::RecallTask`
- **JK3MP** · applies · Sequencer.cpp Recall. Recall the current task and preserve pending commands for resumed execution. `icarus/Sequencer.cpp:CSequencer::Interrupt`, `icarus/Sequencer.cpp:CSequencer::Recall`, `icarus/TaskManager.cpp:CTaskManager::RecallTask`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-letterbox

**Animate cinematic letterboxing** · `mission.letterbox`

Scene framing is independent of view-motion interpolation.

- **JK2SP** · applies · cg_camera.cpp CGCam_DrawWideScreen. Update and draw the widescreen bars independently of a camera color fade. `cgame/cg_camera.cpp:CGCam_DrawWideScreen`, `cgame/cg_camera.cpp:CGCam_UpdateBarFade`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · cg_camera.cpp CGCam_DrawWideScreen. Update and draw the widescreen bars independently of a camera color fade. `cgame/cg_camera.cpp:CGCam_DrawWideScreen`, `cgame/cg_camera.cpp:CGCam_UpdateBarFade`
- **JK3MP** · excluded · the MP camera bridge warns rather than executing campaign cinematic commands.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-location-wait

**Wait for an actor to enter a named location** · `mission.location-wait`

Event_GetLocation reads position state without proving pending task completion.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetLocation. Compare the current location and leave a pending task when the requested location has not been reached. `game/Q3_Interface.cpp:Q3_SetLocation`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetLocation. Compare the current location and leave a pending task when the requested location has not been reached. `game/Q3_Interface.cpp:Q3_SetLocation`
- **JK3MP** · excluded · server callback warns that Q3_SetLocation is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-loop

**Repeat an ICARUS loop body** · `mission.loop`

Q3Icarus sequence generation is distinct from actor death stopping root loops.

- **JK2SP** · applies · Sequencer.cpp CheckLoop. Execute counted or indefinite script repetitions. `icarus/Sequencer.cpp:CSequencer::CheckLoop`, `icarus/Sequencer.cpp:CSequencer::ParseLoop`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp CheckLoop. Execute counted or indefinite script repetitions. `icarus/Sequencer.cpp:CSequencer::CheckLoop`, `icarus/Sequencer.cpp:CSequencer::ParseLoop`
- **JK3MP** · applies · Sequencer.cpp CheckLoop. Execute counted or indefinite script repetitions. `icarus/Sequencer.cpp:CSequencer::CheckLoop`, `icarus/Sequencer.cpp:CSequencer::ParseLoop`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-lower-animation

**Request a legs-only animation** · `mission.lower-animation`

PlayAnimation and Event_PlayUpperAnim distinguish body channel ownership.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAnimLower. Schedule a legs animation with its own completion task. `game/Q3_Interface.cpp:Q3_SetAnimLower`, `game/Q3_Interface.cpp:SetLowerAnim`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAnimLower. Schedule a legs animation with its own completion task. `game/Q3_Interface.cpp:Q3_SetAnimLower`, `game/Q3_Interface.cpp:SetLowerAnim`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAnimLower. Schedule a legs animation with its own completion task. `game/g_ICARUScb.c:Q3_SetAnimLower`, `game/g_ICARUScb.c:SetLowerAnim`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-model-playback

**Enable model looping or shader animation** · `mission.model-playback`

Event_SetBrushFrame supplies frame values separately from playback mode.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetDisableShaderAnims. Enable or suppress shader playback and looping separately from explicit frame assignment. `game/Q3_Interface.cpp:Q3_SetDisableShaderAnims`, `game/Q3_Interface.cpp:Q3_SetLoopAnim`, `game/Q3_Interface.cpp:Q3_SetShaderAnim`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetDisableShaderAnims. Enable or suppress shader playback and looping separately from explicit frame assignment. `game/Q3_Interface.cpp:Q3_SetDisableShaderAnims`, `game/Q3_Interface.cpp:Q3_SetLoopAnim`, `game/Q3_Interface.cpp:Q3_SetShaderAnim`
- **JK3MP** · excluded · server callback warns that Q3_SetDisableShaderAnims is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-motion-input

**Force movement input or velocity** · `mission.motion-input`

Event_SetActor changes command inputs independently of destination assignment.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetForwardMove. Write forced movement input or velocity directly rather than authoring a navigation goal. `game/Q3_Interface.cpp:Q3_SetForwardMove`, `game/Q3_Interface.cpp:Q3_SetRightMove`, `game/Q3_Interface.cpp:Q3_SetVelocity`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetForwardMove. Write forced movement input or velocity directly rather than authoring a navigation goal. `game/Q3_Interface.cpp:Q3_SetForwardMove`, `game/Q3_Interface.cpp:Q3_SetRightMove`, `game/Q3_Interface.cpp:Q3_SetVelocity`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetVelocity. Write forced movement input or velocity directly rather than authoring a navigation goal. `game/g_ICARUScb.c:Q3_SetVelocity`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-movement-orders

**Set pursuit and movement permission flags** · `mission.movement-orders`

ForcedMarch and RangedChaseEnabled feed action selection before locomotion.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetChaseEnemies. Modify march, stance, movement speed mode, chase and routing preferences. `game/Q3_Interface.cpp:Q3_SetChaseEnemies`, `game/Q3_Interface.cpp:Q3_SetCrouched`, `game/Q3_Interface.cpp:Q3_SetDontFlee`, `game/Q3_Interface.cpp:Q3_SetForcedMarch`, `game/Q3_Interface.cpp:Q3_SetLean`, `game/Q3_Interface.cpp:Q3_SetNoAvoid`, `game/Q3_Interface.cpp:Q3_SetRunning`, `game/Q3_Interface.cpp:Q3_SetUseCpNearest`, `game/Q3_Interface.cpp:Q3_SetWalking`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetChaseEnemies. Modify march, stance, movement speed mode, chase and routing preferences. `game/Q3_Interface.cpp:Q3_SetChaseEnemies`, `game/Q3_Interface.cpp:Q3_SetCrouched`, `game/Q3_Interface.cpp:Q3_SetDontFlee`, `game/Q3_Interface.cpp:Q3_SetForcedMarch`, `game/Q3_Interface.cpp:Q3_SetLean`, `game/Q3_Interface.cpp:Q3_SetNoAvoid`, `game/Q3_Interface.cpp:Q3_SetRunning`, `game/Q3_Interface.cpp:Q3_SetUseCpNearest`, `game/Q3_Interface.cpp:Q3_SetWalking`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetChaseEnemies. Change chase, flee, stance, march, route preference and avoidance flags. `game/g_ICARUScb.c:Q3_SetChaseEnemies`, `game/g_ICARUScb.c:Q3_SetCrouched`, `game/g_ICARUScb.c:Q3_SetDontFlee`, `game/g_ICARUScb.c:Q3_SetForcedMarch`, `game/g_ICARUScb.c:Q3_SetNoAvoid`, `game/g_ICARUScb.c:Q3_SetRunning`, `game/g_ICARUScb.c:Q3_SetUseCpNearest`, `game/g_ICARUScb.c:Q3_SetWalking`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-mover-interpolation

**Interpolate and complete mover commands** · `mission.mover-interpolation`

Native mover execution must resolve movement and facing separately from actor relocation.

- **JK2SP** · applies · Q3_Interface.cpp Blocked_Mover. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks. `game/Q3_Interface.cpp:Blocked_Mover`, `game/Q3_Interface.cpp:Q3_Lerp2Angles`, `game/Q3_Interface.cpp:Q3_Lerp2End`, `game/Q3_Interface.cpp:Q3_Lerp2Origin`, `game/Q3_Interface.cpp:Q3_Lerp2Pos`, `game/Q3_Interface.cpp:Q3_Lerp2Start`, `game/Q3_Interface.cpp:anglerCallback`, `game/Q3_Interface.cpp:moveAndRotateCallback`, `game/Q3_Interface.cpp:moverCallback`, `icarus/TaskManager.cpp:CTaskManager::Move`, `icarus/TaskManager.cpp:CTaskManager::Rotate`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Lerp2Pos. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks. `game/Q3_Interface.cpp:Blocked_Mover`, `game/Q3_Interface.cpp:CQuake3GameInterface::Lerp2Angles`, `game/Q3_Interface.cpp:CQuake3GameInterface::Lerp2Pos`, `game/Q3_Interface.cpp:Q3_Lerp2Origin`, `game/Q3_Interface.cpp:anglerCallback`, `game/Q3_Interface.cpp:moveAndRotateCallback`, `game/Q3_Interface.cpp:moverCallback`, `icarus/TaskManager.cpp:CTaskManager::Move`, `icarus/TaskManager.cpp:CTaskManager::Rotate`
- **JK3MP** · applies · g_ICARUScb.c Blocked_Mover. MOVE and ROTATE interpolate position and angles, handle blocked travel and release the corresponding navigation and facing tasks. `game/g_ICARUScb.c:Blocked_Mover`, `game/g_ICARUScb.c:Q3_Lerp2Angles`, `game/g_ICARUScb.c:Q3_Lerp2End`, `game/g_ICARUScb.c:Q3_Lerp2Origin`, `game/g_ICARUScb.c:Q3_Lerp2Pos`, `game/g_ICARUScb.c:Q3_Lerp2Start`, `game/g_ICARUScb.c:anglerCallback`, `game/g_ICARUScb.c:moveAndRotateCallback`, `game/g_ICARUScb.c:moverCallback`, `icarus/Q3_Interface.cpp:Q3_Lerp2Angles`, `icarus/Q3_Interface.cpp:Q3_Lerp2End`, `icarus/Q3_Interface.cpp:Q3_Lerp2Origin`, `icarus/Q3_Interface.cpp:Q3_Lerp2Pos`, `icarus/Q3_Interface.cpp:Q3_Lerp2Start`, `icarus/TaskManager.cpp:CTaskManager::Move`, `icarus/TaskManager.cpp:CTaskManager::Rotate`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-named-task

**Group and complete named ICARUS tasks** · `mission.named-task`

ScriptThread execution is independent of task grouping and named completion.

- **JK2SP** · applies · Sequencer.cpp ParseTask. Resolve declared tasks by name and route DO callbacks through the selected sequence. `icarus/Sequencer.cpp:CSequencer::AddTaskSequence`, `icarus/Sequencer.cpp:CSequencer::Callback`, `icarus/Sequencer.cpp:CSequencer::CheckDo`, `icarus/Sequencer.cpp:CSequencer::GetTaskSequence`, `icarus/Sequencer.cpp:CSequencer::ParseTask`, `icarus/TaskManager.cpp:CTaskGroup::Add`, `icarus/TaskManager.cpp:CTaskGroup::CTaskGroup`, `icarus/TaskManager.cpp:CTaskGroup::Init`, `icarus/TaskManager.cpp:CTaskGroup::MarkTaskComplete`, `icarus/TaskManager.cpp:CTaskGroup::SetGUID`, `icarus/TaskManager.cpp:CTaskGroup::~CTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::AddTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@1`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@2`, `icarus/TaskManager.cpp:CTaskManager::MarkTask`, `icarus/taskmanager.h:GetParent`, `icarus/taskmanager.h:SetParent`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp ParseTask. Resolve declared tasks by name and route DO callbacks through the selected sequence. `icarus/Sequencer.cpp:CSequencer::AddTaskSequence`, `icarus/Sequencer.cpp:CSequencer::Callback`, `icarus/Sequencer.cpp:CSequencer::CheckDo`, `icarus/Sequencer.cpp:CSequencer::GetTaskSequence`, `icarus/Sequencer.cpp:CSequencer::ParseTask`, `icarus/TaskManager.cpp:CTaskGroup::Add`, `icarus/TaskManager.cpp:CTaskGroup::CTaskGroup`, `icarus/TaskManager.cpp:CTaskGroup::Init`, `icarus/TaskManager.cpp:CTaskGroup::MarkTaskComplete`, `icarus/TaskManager.cpp:CTaskGroup::SetGUID`, `icarus/TaskManager.cpp:CTaskGroup::~CTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::AddTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@1`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@2`, `icarus/TaskManager.cpp:CTaskManager::MarkTask`, `icarus/taskmanager.h:GetParent`, `icarus/taskmanager.h:SetParent`
- **JK3MP** · applies · Sequencer.cpp ParseTask. Resolve declared tasks by name and route DO callbacks through the selected sequence. `icarus/Sequencer.cpp:CSequencer::AddTaskSequence`, `icarus/Sequencer.cpp:CSequencer::Callback`, `icarus/Sequencer.cpp:CSequencer::CheckDo`, `icarus/Sequencer.cpp:CSequencer::GetTaskSequence`, `icarus/Sequencer.cpp:CSequencer::ParseTask`, `icarus/TaskManager.cpp:CTaskGroup::Add`, `icarus/TaskManager.cpp:CTaskGroup::CTaskGroup`, `icarus/TaskManager.cpp:CTaskGroup::Init`, `icarus/TaskManager.cpp:CTaskGroup::MarkTaskComplete`, `icarus/TaskManager.cpp:CTaskGroup::SetGUID`, `icarus/TaskManager.cpp:CTaskGroup::~CTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::AddTaskGroup`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@1`, `icarus/TaskManager.cpp:CTaskManager::GetTaskGroup@2`, `icarus/TaskManager.cpp:CTaskManager::MarkTask`, `icarus/taskmanager.h:GetParent`, `icarus/taskmanager.h:SetParent`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-named-use

**Invoke a named target as the script owner** · `mission.named-use`

ActivateNamedTargets is distinct from suspending or inserting an AFFECT receiver.

- **JK2SP** · applies · TaskManager.cpp Use. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. `icarus/TaskManager.cpp:CTaskManager::Use`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Use. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. `game/Q3_Interface.cpp:CQuake3GameInterface::Use`, `icarus/TaskManager.cpp:CTaskManager::Use`
- **JK3MP** · applies · Q3_Interface.cpp Q3_Use. ICARUS USE resolves a target operand and issues activation as the script owner, including the SP walker handling where available. `icarus/Q3_Interface.cpp:Q3_Use`, `icarus/TaskManager.cpp:CTaskManager::Use`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-objective-reset

**Clear the objective collection** · `mission.objective-reset`

SetObjective normally addresses one objective rather than a full reset.

- **JK2SP** · applies · Q3_Interface.cpp Q3_ObjectiveClearAll. Clear objective state en masse apart from the display and completion operations. `game/Q3_Interface.cpp:Q3_ObjectiveClearAll`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_ObjectiveClearAll. Clear objective state en masse apart from the display and completion operations. `game/Q3_Interface.cpp:Q3_ObjectiveClearAll`
- **JK3MP** · excluded · multiplayer round state does not use this campaign progression decision.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-player-lock

**Gate player input and weapon access** · `mission.player-lock`

idPlayer::Event_SetActor is distinct from presentation-only cinematic state.

- **JK2SP** · applies · Q3_SetPlayerLocked and Q3_SetLockPlayerWeapons gate control separately. `game/Q3_Interface.cpp:Q3_SetLockPlayerWeapons`, `game/Q3_Interface.cpp:Q3_SetPlayerLocked`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_SetPlayerLocked and Q3_SetLockPlayerWeapons gate control separately. `game/Q3_Interface.cpp:Q3_SetLockPlayerWeapons`, `game/Q3_Interface.cpp:Q3_SetPlayerLocked`
- **JK3MP** · excluded · server callback warns that Q3_SetLockPlayerWeapons is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-power-limits

**Apply script Force ranks and prohibitions** · `mission.power-limits`

Event_SetActor changes gameplay permissions independently of Force execution.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetForcePowerLevel. Set Force power ranks and restrictions on Force use, mind tricks or acrobatics. `game/Q3_Interface.cpp:Q3_SetForcePowerLevel`, `game/Q3_Interface.cpp:Q3_SetNoAcrobatics`, `game/Q3_Interface.cpp:Q3_SetNoForce`, `game/Q3_Interface.cpp:Q3_SetNoMindTrick`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetNoAcrobatics. Set Force power ranks and restrictions on Force use, mind tricks or acrobatics. `game/Q3_Interface.cpp:Q3_SetNoAcrobatics`, `game/Q3_Interface.cpp:Q3_SetNoForce`, `game/Q3_Interface.cpp:Q3_SetNoMindTrick`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetForcePowerLevel. Set available power rank and actor movement or Force restrictions. `game/g_ICARUScb.c:Q3_SetForcePowerLevel`, `game/g_ICARUScb.c:Q3_SetNoAcrobatics`, `game/g_ICARUScb.c:Q3_SetNoForce`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-prisoner-count

**Update prisoner progress on variable writes** · `mission.prisoner-count`

Event_TestFloatVar does not establish objective-specific callbacks.

- **JK2SP** · excluded · Q3_SetVar writes declared script values without the Academy PrisonerObjCheck hook for ui_prisonerobj_currtotal or maxtotal. A prisoner spawner does not update those counters.
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp PrisonerObjCheck. Update the prisoner objective counter on a matching script variable change. `game/Q3_Interface.cpp:CQuake3GameInterface::PrisonerObjCheck`
- **JK3MP** · excluded · multiplayer round state does not use this campaign progression decision.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-property-dispatch

**Dispatch SET by property type** · `mission.property-dispatch`

Q3Icarus and Event_SetActor route setter requests before domain-specific decisions.

- **JK2SP** · applies · TaskManager.cpp SetCommand. SET resolves property and value operands and forwards the command to the game-side setter. `icarus/TaskManager.cpp:CTaskManager::SetCommand`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · TaskManager.cpp SetCommand. SET resolves property and value operands and forwards the command to the game-side setter. `icarus/TaskManager.cpp:CTaskManager::SetCommand`
- **JK3MP** · applies · Q3_Interface.cpp Q3_Set. SET resolves property and value operands and forwards the command to the game-side setter. `icarus/Q3_Interface.cpp:Q3_Set`, `icarus/TaskManager.cpp:CTaskManager::SetCommand`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-random

**Draw a random ICARUS operand** · `mission.random`

Q3Icarus expression handling is distinct from conditional branch evaluation.

- **JK2SP** · applies · Interface_Init assigns Q_flrand to I_Random (85f5846). The task manager draws ID_RANDOM operands and caches a randomized wait deadline. `game/Q3_Interface.cpp:Interface_Init`, `icarus/TaskManager.cpp:CTaskManager::Wait`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Random. Draw script-requested random values from the gameplay generator. `game/Q3_Interface.cpp:CQuake3GameInterface::Random`
- **JK3MP** · applies · The server ICARUS bridge assigns Q_flrand to I_Random. TaskManager handles numeric draws and timed waits in the server interpreter. `icarus/Q3_Interface.cpp:Interface_Init`, `icarus/TaskManager.cpp:CTaskManager::GetFloat`, `icarus/TaskManager.cpp:CTaskManager::Wait`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-render-flags

**Set actor visibility and lighting policy** · `mission.render-flags`

Event_SetScriptInvisible is distinct from broadcast, culling radius and additional lighting.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetMoreLight. Set broadcast, extra lighting and cinematic cull radius independently of gameplay targeting. `game/Q3_Interface.cpp:Q3_SetMoreLight`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetBroadcast. Set broadcast, extra lighting and cinematic cull radius independently of gameplay targeting. `game/Q3_Interface.cpp:Q3_SetBroadcast`, `game/Q3_Interface.cpp:Q3_SetMoreLight`, `game/Q3_Interface.cpp:Q3_SetRenderCullRadius`
- **JK3MP** · excluded · server callback warns that Q3_SetMoreLight is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-retarget

**Rewrite entity targets and aliases** · `mission.retarget`

FindActorTarget reads the namespace while retargeting changes it.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetPainTarget. Replace pain and removal recipients, trigger targets or lookup identity. `game/Q3_Interface.cpp:Q3_SetPainTarget`, `game/Q3_Interface.cpp:Q3_SetRemoveTarget`, `game/Q3_Interface.cpp:Q3_SetTarget`, `game/Q3_Interface.cpp:Q3_SetTarget2`, `game/Q3_Interface.cpp:Q3_SetTargetName`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetPainTarget. Replace pain and removal recipients, trigger targets or lookup identity. `game/Q3_Interface.cpp:Q3_SetPainTarget`, `game/Q3_Interface.cpp:Q3_SetRemoveTarget`, `game/Q3_Interface.cpp:Q3_SetTarget`, `game/Q3_Interface.cpp:Q3_SetTarget2`, `game/Q3_Interface.cpp:Q3_SetTargetName`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetRemoveTarget. Replace a script recipient, removal target or lookup name. `game/g_ICARUScb.c:Q3_SetRemoveTarget`, `game/g_ICARUScb.c:Q3_SetTarget`, `game/g_ICARUScb.c:Q3_SetTargetName`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-roff-event

**Dispatch MP ROFF notetrack cues** · `mission.roff-event`

Campaign ROFF transforms and events do not prove a multiplayer callback.

- **JK2SP** · excluded · Outcast G_Roff calls G_RoffNotetrackCallback for effect and sound cues under mission.roff.events. This row concerns the separate MP server callback.
- **JK2MP** · applies · G_ROFF_NotetrackCallback interprets server track events separately from playback. `game/g_utils.c:G_ROFF_NotetrackCallback`
- **JK3SP** · excluded · Academy G_Roff also dispatches USE and loop cues through the campaign callback under mission.roff.events. The MP callback is a separate owner.
- **JK3MP** · applies · G_ROFF_NotetrackCallback interprets server track events separately from playback. `game/g_utils.c:G_ROFF_NotetrackCallback`

Discovery evidence in [retail first lifecycle](jkx-systems-source-inventory.md#retail-first-lifecycle).

### Scope mission-script-association

**Associate script owners with entities** · `mission.script-association`

FindAffectReceiver performs lookup independently of interpreter registration lifetime.

- **JK2SP** · applies · g_ICARUS.cpp ICARUS_AssociateEnt. Bind a game entity to the interpreter and maintain its association on removal. `game/g_ICARUS.cpp:ICARUS_AssociateEnt`, `game/g_ICARUS.cpp:ICARUS_LinkEntity`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp AssociateEntity. Bind a game entity to the interpreter and maintain its association on removal. `game/Q3_Interface.cpp:CQuake3GameInterface::AssociateEntity`, `game/Q3_Interface.cpp:CQuake3GameInterface::FreeEntity`, `game/Q3_Interface.cpp:CQuake3GameInterface::InitEntity`, `game/Q3_Interface.cpp:CQuake3GameInterface::ValidEntity`
- **JK3MP** · applies · GameInterface.cpp ICARUS_AssociateEnt. Bind a game entity to the interpreter and maintain its association on removal. `icarus/GameInterface.cpp:ICARUS_AssociateEnt`, `icarus/GameInterface.cpp:ICARUS_LinkEntity`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-script-registry

**Register and precache script dependencies** · `mission.script-registry`

Q3Icarus resolves dependencies before ScriptRunner activation.

- **JK2SP** · applies · Q3_Interface.cpp Q3_ReadScript. Register and retrieve compiled scripts and precache dependencies before execution. `game/Q3_Interface.cpp:Q3_ReadScript`, `game/g_ICARUS.cpp:ICARUS_GetScript`, `game/g_ICARUS.cpp:ICARUS_InterrogateScript`, `game/g_ICARUS.cpp:ICARUS_PrecacheEnt`, `game/g_ICARUS.cpp:ICARUS_RegisterScript`, `game/g_ICARUS.cpp:ICARUS_Shutdown`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp RegisterScript. Register and retrieve compiled scripts and precache dependencies before execution. `game/Q3_Interface.cpp:CQuake3GameInterface::LoadFile`, `game/Q3_Interface.cpp:CQuake3GameInterface::MakeValidScriptName`, `game/Q3_Interface.cpp:CQuake3GameInterface::PrecacheEntity`, `game/Q3_Interface.cpp:CQuake3GameInterface::PrecacheFromSet`, `game/Q3_Interface.cpp:CQuake3GameInterface::PrecacheScript`, `game/Q3_Interface.cpp:CQuake3GameInterface::PrecacheSound`, `game/Q3_Interface.cpp:CQuake3GameInterface::RegisterScript`
- **JK3MP** · applies · GameInterface.cpp ICARUS_GetIDForString. Register and retrieve compiled scripts and precache dependencies before execution. `icarus/GameInterface.cpp:ICARUS_GetIDForString`, `icarus/GameInterface.cpp:ICARUS_GetScript`, `icarus/GameInterface.cpp:ICARUS_Init`, `icarus/GameInterface.cpp:ICARUS_InterrogateScript`, `icarus/GameInterface.cpp:ICARUS_PrecacheEnt`, `icarus/GameInterface.cpp:ICARUS_RegisterScript`, `icarus/GameInterface.cpp:ICARUS_Shutdown`, `icarus/GameInterface.cpp:ICARUS_SoundPrecache`, `icarus/Q3_Interface.cpp:Interface_Init`, `icarus/Q3_Interface.cpp:Q3_ReadScript`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-sequence-dispatch

**Execute nested sequences and restore continuations** · `mission.sequence-dispatch`

Q3Icarus lowering and native threads separate nested runs from actor callback insertion.

- **JK2SP** · applies · Sequencer.cpp ParseRun. Order commands in child sequences, route nested runs and restore the return sequence on completion. `icarus/Sequence.cpp:CSequence::AddChild`, `icarus/Sequence.cpp:CSequence::CSequence`, `icarus/Sequence.cpp:CSequence::Create`, `icarus/Sequence.cpp:CSequence::Delete`, `icarus/Sequence.cpp:CSequence::GetChild`, `icarus/Sequence.cpp:CSequence::HasChild`, `icarus/Sequence.cpp:CSequence::HasFlag`, `icarus/Sequence.cpp:CSequence::PopCommand`, `icarus/Sequence.cpp:CSequence::PushCommand`, `icarus/Sequence.cpp:CSequence::RemoveChild`, `icarus/Sequence.cpp:CSequence::RemoveFlag`, `icarus/Sequence.cpp:CSequence::SetFlag`, `icarus/Sequence.cpp:CSequence::SetParent`, `icarus/Sequence.cpp:CSequence::SetReturn`, `icarus/Sequence.cpp:CSequence::~CSequence`, `icarus/Sequencer.cpp:CSequencer::AddSequence@1`, `icarus/Sequencer.cpp:CSequencer::AddSequence@2`, `icarus/Sequencer.cpp:CSequencer::AddStream`, `icarus/Sequencer.cpp:CSequencer::CSequencer`, `icarus/Sequencer.cpp:CSequencer::CheckRun`, `icarus/Sequencer.cpp:CSequencer::Create`, `icarus/Sequencer.cpp:CSequencer::DeleteStream`, `icarus/Sequencer.cpp:CSequencer::DestroySequence`, `icarus/Sequencer.cpp:CSequencer::Free`, `icarus/Sequencer.cpp:CSequencer::GetSequence`, `icarus/Sequencer.cpp:CSequencer::Init`, `icarus/Sequencer.cpp:CSequencer::ParseRun`, `icarus/Sequencer.cpp:CSequencer::PopCommand`, `icarus/Sequencer.cpp:CSequencer::Prep`, `icarus/Sequencer.cpp:CSequencer::Prime`, `icarus/Sequencer.cpp:CSequencer::PushCommand`, `icarus/Sequencer.cpp:CSequencer::RemoveSequence`, `icarus/Sequencer.cpp:CSequencer::ReturnSequence`, `icarus/Sequencer.cpp:CSequencer::Route`, `icarus/Sequencer.cpp:CSequencer::~CSequencer`, `icarus/sequence.h:GetFlags`, `icarus/sequence.h:GetID`, `icarus/sequence.h:GetIterations`, `icarus/sequence.h:GetNumChildren`, `icarus/sequence.h:GetNumCommands`, `icarus/sequence.h:GetParent`, `icarus/sequence.h:GetReturn`, `icarus/sequence.h:SetFlags`, `icarus/sequence.h:SetID`, `icarus/sequence.h:SetIterations`, `icarus/sequence.h:SetOwner`, `icarus/sequencer.h:GetInterface`, `icarus/sequencer.h:GetOwner`, `icarus/sequencer.h:GetOwnerID`, `icarus/sequencer.h:GetTaskManager`, `icarus/sequencer.h:SetOwnerID`, `icarus/sequencer.h:SetTaskManager`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp ParseRun. Order commands in child sequences, route nested runs and restore the return sequence on completion. `game/Q3_Interface.cpp:CQuake3GameInterface::RunScript`, `icarus/IcarusImplementation.cpp:CIcarus::Run`, `icarus/IcarusImplementation.cpp:CIcarus::Update`, `icarus/Sequence.cpp:CSequence::AddChild`, `icarus/Sequence.cpp:CSequence::CSequence`, `icarus/Sequence.cpp:CSequence::Create`, `icarus/Sequence.cpp:CSequence::Delete`, `icarus/Sequence.cpp:CSequence::GetChildByID`, `icarus/Sequence.cpp:CSequence::GetChildByIndex`, `icarus/Sequence.cpp:CSequence::HasChild`, `icarus/Sequence.cpp:CSequence::HasFlag`, `icarus/Sequence.cpp:CSequence::PopCommand`, `icarus/Sequence.cpp:CSequence::PushCommand`, `icarus/Sequence.cpp:CSequence::RemoveChild`, `icarus/Sequence.cpp:CSequence::RemoveFlag`, `icarus/Sequence.cpp:CSequence::SetFlag`, `icarus/Sequence.cpp:CSequence::SetParent`, `icarus/Sequence.cpp:CSequence::SetReturn`, `icarus/Sequence.cpp:CSequence::~CSequence`, `icarus/Sequencer.cpp:CSequencer::AddSequence@1`, `icarus/Sequencer.cpp:CSequencer::AddSequence@2`, `icarus/Sequencer.cpp:CSequencer::AddStream`, `icarus/Sequencer.cpp:CSequencer::CSequencer`, `icarus/Sequencer.cpp:CSequencer::CheckRun`, `icarus/Sequencer.cpp:CSequencer::Create`, `icarus/Sequencer.cpp:CSequencer::DeleteStream`, `icarus/Sequencer.cpp:CSequencer::DestroySequence`, `icarus/Sequencer.cpp:CSequencer::Free`, `icarus/Sequencer.cpp:CSequencer::GetSequence`, `icarus/Sequencer.cpp:CSequencer::Init`, `icarus/Sequencer.cpp:CSequencer::ParseRun`, `icarus/Sequencer.cpp:CSequencer::PopCommand`, `icarus/Sequencer.cpp:CSequencer::Prep`, `icarus/Sequencer.cpp:CSequencer::Prime`, `icarus/Sequencer.cpp:CSequencer::PushCommand`, `icarus/Sequencer.cpp:CSequencer::RemoveSequence`, `icarus/Sequencer.cpp:CSequencer::ReturnSequence`, `icarus/Sequencer.cpp:CSequencer::Route`, `icarus/Sequencer.cpp:CSequencer::~CSequencer`, `icarus/sequence.h:GetFlags`, `icarus/sequence.h:GetID`, `icarus/sequence.h:GetIterations`, `icarus/sequence.h:GetNumChildren`, `icarus/sequence.h:GetNumCommands`, `icarus/sequence.h:GetParent`, `icarus/sequence.h:GetReturn`, `icarus/sequence.h:SetFlags`, `icarus/sequence.h:SetID`, `icarus/sequence.h:SetIterations`, `icarus/sequence.h:operator delete`, `icarus/sequence.h:operator new`, `icarus/sequencer.h:GetID`, `icarus/sequencer.h:GetOwnerID`, `icarus/sequencer.h:GetTaskManager`, `icarus/sequencer.h:SetOwnerID`, `icarus/sequencer.h:SetTaskManager`, `icarus/sequencer.h:operator delete`, `icarus/sequencer.h:operator new`
- **JK3MP** · applies · Sequencer.cpp ParseRun. Order commands in child sequences, route nested runs and restore the return sequence on completion. `icarus/Sequence.cpp:CSequence::AddChild`, `icarus/Sequence.cpp:CSequence::CSequence`, `icarus/Sequence.cpp:CSequence::Create`, `icarus/Sequence.cpp:CSequence::Delete`, `icarus/Sequence.cpp:CSequence::GetChildByIndex`, `icarus/Sequence.cpp:CSequence::HasChild`, `icarus/Sequence.cpp:CSequence::HasFlag`, `icarus/Sequence.cpp:CSequence::PopCommand`, `icarus/Sequence.cpp:CSequence::PushCommand`, `icarus/Sequence.cpp:CSequence::RemoveChild`, `icarus/Sequence.cpp:CSequence::RemoveFlag`, `icarus/Sequence.cpp:CSequence::SetFlag`, `icarus/Sequence.cpp:CSequence::SetParent`, `icarus/Sequence.cpp:CSequence::SetReturn`, `icarus/Sequence.cpp:CSequence::~CSequence`, `icarus/Sequencer.cpp:CSequencer::AddSequence@1`, `icarus/Sequencer.cpp:CSequencer::AddSequence@2`, `icarus/Sequencer.cpp:CSequencer::AddStream`, `icarus/Sequencer.cpp:CSequencer::CSequencer`, `icarus/Sequencer.cpp:CSequencer::CheckRun`, `icarus/Sequencer.cpp:CSequencer::Create`, `icarus/Sequencer.cpp:CSequencer::DeleteStream`, `icarus/Sequencer.cpp:CSequencer::DestroySequence`, `icarus/Sequencer.cpp:CSequencer::Free`, `icarus/Sequencer.cpp:CSequencer::GetSequence`, `icarus/Sequencer.cpp:CSequencer::Init`, `icarus/Sequencer.cpp:CSequencer::ParseRun`, `icarus/Sequencer.cpp:CSequencer::PopCommand`, `icarus/Sequencer.cpp:CSequencer::Prep`, `icarus/Sequencer.cpp:CSequencer::Prime`, `icarus/Sequencer.cpp:CSequencer::PushCommand`, `icarus/Sequencer.cpp:CSequencer::RemoveSequence`, `icarus/Sequencer.cpp:CSequencer::ReturnSequence`, `icarus/Sequencer.cpp:CSequencer::Route`, `icarus/Sequencer.cpp:CSequencer::~CSequencer`, `icarus/sequence.h:GetFlags`, `icarus/sequence.h:GetID`, `icarus/sequence.h:GetIterations`, `icarus/sequence.h:GetNumChildren`, `icarus/sequence.h:GetNumCommands`, `icarus/sequence.h:GetParent`, `icarus/sequence.h:GetReturn`, `icarus/sequence.h:SetFlags`, `icarus/sequence.h:SetID`, `icarus/sequence.h:SetIterations`, `icarus/sequence.h:SetOwner`, `icarus/sequence.h:operator delete`, `icarus/sequence.h:operator new`, `icarus/sequencer.h:GetInterface`, `icarus/sequencer.h:GetOwner`, `icarus/sequencer.h:GetOwnerID`, `icarus/sequencer.h:GetTaskManager`, `icarus/sequencer.h:SetOwnerID`, `icarus/sequencer.h:SetTaskManager`, `icarus/sequencer.h:operator delete`, `icarus/sequencer.h:operator new`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-sequence-flush

**Flush queued sequences** · `mission.sequence-flush`

FlushActorCallbacks is also relevant outside the cinematic skip route.

- **JK2SP** · applies · Sequencer.cpp CheckFlush. Process an explicit ID_FLUSH by dropping pending sequences. `icarus/Sequencer.cpp:CSequencer::CheckFlush`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Sequencer.cpp CheckFlush. Process an explicit ID_FLUSH by dropping pending sequences. `icarus/Sequencer.cpp:CSequencer::CheckFlush`
- **JK3MP** · applies · Sequencer.cpp CheckFlush. Process an explicit ID_FLUSH by dropping pending sequences. `icarus/Sequencer.cpp:CSequencer::CheckFlush`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-server-aggression

**Write MP NPC aggression** · `mission.server-aggression`

Event_SetActor campaign aggression has separate scope and explicit MP exclusion.

- **JK2SP** · excluded · SP Q3_SetAggression is already covered by mission.actor-stats.aggression. There is no separate server-side ICARUS aggression callback in SP.
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · excluded · SP Q3_SetAggression is already covered by mission.actor-stats.aggression. There is no separate server-side ICARUS aggression callback in SP.
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAggression. Server script setter overrides combat aggression in NPC stats. `game/g_ICARUScb.c:Q3_SetAggression`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-server-variables

**Resolve server script variables** · `mission.server-variables`

Event_FloatVar belongs to campaign scripting, outside the server game bridge.

- **JK2SP** · excluded · Q3_SetVar and Q3_GetFloat access the campaign register in mission.variables. There is no additional server-to-game callback boundary.
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · excluded · CQuake3GameInterface::SetVar and GetFloat use the campaign variable store in mission.variables. The separate multiplayer register bridge is absent.
- **JK3MP** · applies · g_ICARUScb.c Q3_GetFloat. Propagate typed ICARUS values through the server register and game callback path. `game/g_ICARUScb.c:Q3_GameSideCheckStringCounterIncrement`, `game/g_ICARUScb.c:Q3_GetFloat`, `game/g_ICARUScb.c:Q3_GetString`, `game/g_ICARUScb.c:Q3_GetVector`, `icarus/Q3_Interface.cpp:Q3_CheckStringCounterIncrement`, `icarus/Q3_Interface.cpp:Q3_GetFloat`, `icarus/Q3_Interface.cpp:Q3_GetString`, `icarus/Q3_Interface.cpp:Q3_GetVector`, `icarus/Q3_Interface.cpp:Q3_SetVar`, `icarus/Q3_Registers.cpp:Q3_DeclareVariable`, `icarus/Q3_Registers.cpp:Q3_FreeVariable`, `icarus/Q3_Registers.cpp:Q3_GetFloatVariable`, `icarus/Q3_Registers.cpp:Q3_GetStringVariable`, `icarus/Q3_Registers.cpp:Q3_GetVectorVariable`, `icarus/Q3_Registers.cpp:Q3_InitVariables`, `icarus/Q3_Registers.cpp:Q3_SetFloatVariable`, `icarus/Q3_Registers.cpp:Q3_SetStringVariable`, `icarus/Q3_Registers.cpp:Q3_SetVectorVariable`, `icarus/Q3_Registers.cpp:Q3_VariableDeclared`, `icarus/TaskManager.cpp:CTaskManager::Check`, `icarus/TaskManager.cpp:CTaskManager::DeclareVariable`, `icarus/TaskManager.cpp:CTaskManager::FreeVariable`, `icarus/TaskManager.cpp:CTaskManager::Get`, `icarus/TaskManager.cpp:CTaskManager::GetFloat`, `icarus/TaskManager.cpp:CTaskManager::GetVector`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-speech-policy

**Apply actor speech permissions** · `mission.speech-policy`

PlayCombatVoice consumes speech policy separately from squad cooldowns.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetAlertTalk. Enable or suppress alert chatter, combat speech, greetings and responses per actor before squad debouncing. `game/Q3_Interface.cpp:Q3_SetAlertTalk`, `game/Q3_Interface.cpp:Q3_SetCombatTalk`, `game/Q3_Interface.cpp:Q3_SetGreetAllies`, `game/Q3_Interface.cpp:Q3_SetNoResponse`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetAlertTalk. Enable or suppress alert chatter, combat speech, greetings and responses per actor before squad debouncing. `game/Q3_Interface.cpp:Q3_SetAlertTalk`, `game/Q3_Interface.cpp:Q3_SetCombatTalk`, `game/Q3_Interface.cpp:Q3_SetGreetAllies`, `game/Q3_Interface.cpp:Q3_SetNoResponse`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetAlertTalk. Enable or suppress alert chatter, combat speech, greetings and responses per actor before squad debouncing. `game/g_ICARUScb.c:Q3_SetAlertTalk`, `game/g_ICARUScb.c:Q3_SetCombatTalk`, `game/g_ICARUScb.c:Q3_SetGreetAllies`, `game/g_ICARUScb.c:Q3_SetNoResponse`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-squad-permission

**Change script permission to join groups** · `mission.squad-permission`

CombatSquad handles eligibility before tactical membership refresh.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetNoGroups. Apply the Outcast SCF_NO_GROUPS flag without inferring the Academy Hazard troop controller. `game/Q3_Interface.cpp:Q3_SetNoGroups`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · CQuake3GameInterface::Set routes SET_NO_GROUPS through Q3_SetNoGroups. Flag mutation is distinct from later NPC_IsTrooper dispatch. `game/Q3_Interface.cpp:CQuake3GameInterface::Set`
- **JK3MP** · excluded · server callback warns that Q3_SetNoGroups is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-subtitle-policy

**Override subtitle permission** · `mission.subtitle-policy`

Dialogue cue lifetime is independent of per-actor subtitle policy.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetUseSubtitles. Override the actor subtitle policy before deciding whether to show a cue. `game/Q3_Interface.cpp:Q3_SetUseSubtitles`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetUseSubtitles. Override the actor subtitle policy before deciding whether to show a cue. `game/Q3_Interface.cpp:Q3_SetUseSubtitles`
- **JK3MP** · excluded · server callback warns that Q3_SetUseSubtitles is unsupported.

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-task-dispatch

**Schedule and retire individual script commands** · `mission.task-dispatch`

Q4 thread execution is the comparison point for per-command callbacks, apart from named task groups.

- **JK2SP** · applies · TaskManager.cpp Update. Queue executable commands under their task IDs, run the current task and deliver its callback to the sequencer. `icarus/TaskManager.cpp:CTask::CTask`, `icarus/TaskManager.cpp:CTask::Create`, `icarus/TaskManager.cpp:CTask::Free`, `icarus/TaskManager.cpp:CTask::~CTask`, `icarus/TaskManager.cpp:CTaskManager::CTaskManager`, `icarus/TaskManager.cpp:CTaskManager::CallbackCommand`, `icarus/TaskManager.cpp:CTaskManager::Create`, `icarus/TaskManager.cpp:CTaskManager::Free`, `icarus/TaskManager.cpp:CTaskManager::GetCurrentTask`, `icarus/TaskManager.cpp:CTaskManager::Init`, `icarus/TaskManager.cpp:CTaskManager::IsRunning`, `icarus/TaskManager.cpp:CTaskManager::PopTask`, `icarus/TaskManager.cpp:CTaskManager::PushTask`, `icarus/TaskManager.cpp:CTaskManager::Update`, `icarus/TaskManager.cpp:CTaskManager::~CTaskManager`, `icarus/taskmanager.h:GetGUID@1`, `icarus/taskmanager.h:GetGUID@2`, `icarus/taskmanager.h:GetID`, `icarus/taskmanager.h:SetBlock`, `icarus/taskmanager.h:SetGUID`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · TaskManager.cpp Update. Queue executable commands under their task IDs, run the current task and deliver its callback to the sequencer. `icarus/TaskManager.cpp:CTask::CTask`, `icarus/TaskManager.cpp:CTask::Create`, `icarus/TaskManager.cpp:CTask::Free`, `icarus/TaskManager.cpp:CTask::~CTask`, `icarus/TaskManager.cpp:CTaskManager::CTaskManager`, `icarus/TaskManager.cpp:CTaskManager::CallbackCommand`, `icarus/TaskManager.cpp:CTaskManager::Create`, `icarus/TaskManager.cpp:CTaskManager::Free`, `icarus/TaskManager.cpp:CTaskManager::GetCurrentTask`, `icarus/TaskManager.cpp:CTaskManager::GetID`, `icarus/TaskManager.cpp:CTaskManager::Init`, `icarus/TaskManager.cpp:CTaskManager::PopTask`, `icarus/TaskManager.cpp:CTaskManager::PushTask`, `icarus/TaskManager.cpp:CTaskManager::Update`, `icarus/TaskManager.cpp:CTaskManager::~CTaskManager`, `icarus/taskmanager.h:GetGUID@1`, `icarus/taskmanager.h:GetGUID@2`, `icarus/taskmanager.h:GetID`, `icarus/taskmanager.h:IsResident`, `icarus/taskmanager.h:IsRunning`, `icarus/taskmanager.h:SetBlock`, `icarus/taskmanager.h:SetGUID`, `icarus/taskmanager.h:operator delete@1`, `icarus/taskmanager.h:operator delete@2`, `icarus/taskmanager.h:operator delete@3`, `icarus/taskmanager.h:operator new@1`, `icarus/taskmanager.h:operator new@2`, `icarus/taskmanager.h:operator new@3`
- **JK3MP** · applies · TaskManager.cpp Update. Queue executable commands under their task IDs, run the current task and deliver its callback to the sequencer. `icarus/TaskManager.cpp:CTask::CTask`, `icarus/TaskManager.cpp:CTask::Create`, `icarus/TaskManager.cpp:CTask::Free`, `icarus/TaskManager.cpp:CTask::~CTask`, `icarus/TaskManager.cpp:CTaskManager::CTaskManager`, `icarus/TaskManager.cpp:CTaskManager::CallbackCommand`, `icarus/TaskManager.cpp:CTaskManager::Create`, `icarus/TaskManager.cpp:CTaskManager::Free`, `icarus/TaskManager.cpp:CTaskManager::GetCurrentTask`, `icarus/TaskManager.cpp:CTaskManager::Init`, `icarus/TaskManager.cpp:CTaskManager::IsRunning`, `icarus/TaskManager.cpp:CTaskManager::PopTask`, `icarus/TaskManager.cpp:CTaskManager::PushTask`, `icarus/TaskManager.cpp:CTaskManager::Update`, `icarus/TaskManager.cpp:CTaskManager::~CTaskManager`, `icarus/taskmanager.h:GetGUID@1`, `icarus/taskmanager.h:GetGUID@2`, `icarus/taskmanager.h:GetID`, `icarus/taskmanager.h:SetBlock`, `icarus/taskmanager.h:SetGUID`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-text-display

**Send scripted text and select colors** · `mission.text-display`

Objective presentation and voice cues do not account for arbitrary center or scroll text.

- **JK2SP** · applies · Q3_Interface.cpp Q3_CenterPrint. Send centered or scrolling messages and select separate script text colors. `game/Q3_Interface.cpp:Q3_CenterPrint`, `game/Q3_Interface.cpp:Q3_LCARSText`, `game/Q3_Interface.cpp:Q3_ScrollText`, `game/Q3_Interface.cpp:Q3_SetCaptionTextColor`, `game/Q3_Interface.cpp:Q3_SetCenterTextColor`, `game/Q3_Interface.cpp:Q3_SetScrollTextColor`, `game/Q3_Interface.cpp:SetTextColor`, `icarus/TaskManager.cpp:CTaskManager::Print`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp CenterPrint. Send centered or scrolling messages and select separate script text colors. `game/Q3_Interface.cpp:CQuake3GameInterface::CenterPrint`, `game/Q3_Interface.cpp:Q3_LCARSText`, `game/Q3_Interface.cpp:Q3_ScrollText`, `game/Q3_Interface.cpp:Q3_SetCaptionTextColor`, `game/Q3_Interface.cpp:Q3_SetCenterTextColor`, `game/Q3_Interface.cpp:Q3_SetScrollTextColor`, `game/Q3_Interface.cpp:SetTextColor`, `icarus/TaskManager.cpp:CTaskManager::Print`
- **JK3MP** · applies · Q3_CenterPrint sends cp. Scroll and color operations remain separate. `icarus/Q3_Interface.cpp:Q3_CenterPrint`, `icarus/TaskManager.cpp:CTaskManager::Print`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

### Scope mission-time-scale

**Scale scripted time** · `mission.time-scale`

ScriptRunner deadlines alone do not account for scaling the simulation clock.

- **JK2SP** · applies · Q3_Interface.cpp Q3_SetTimeScale. Change the game time scale during scripted execution. `game/Q3_Interface.cpp:Q3_SetTimeScale`
- **JK2MP** · excluded · Outcast MP uses player and bot commands without an ICARUS game interface.
- **JK3SP** · applies · Q3_Interface.cpp Q3_SetTimeScale. Change the game time scale during scripted execution. `game/Q3_Interface.cpp:Q3_SetTimeScale`
- **JK3MP** · applies · g_ICARUScb.c Q3_SetTimeScale. Set the simulation timescale through script. `game/g_ICARUScb.c:Q3_SetTimeScale`

Discovery evidence in [retail first icarus](jkx-mission-source-inventory.md#retail-first-icarus).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation mission-actor-gait

[Apply scripted movement and yaw rates](#scope-mission-actor-gait)

- **JK2SP, JK3SP** · partial · `mission.actor-gait.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. FormatActorSet records walk and run speeds for ApplyScriptMoveSpeed but does not translate the authored yaw rate.
- **JK3MP** · missing. Q3_SetRunSpeed — Event_SetActor rejects multiplayer. No server actor-script path can apply scripted movement and yaw rates.

### Implementation mission-actor-gravity

[Override scripted gravity and friction](#scope-mission-actor-gravity)

- **JK2SP, JK3SP** · missing. Q3Icarus FormatActorSet has no actor gravity or friction setter. World gravity in Q3Map does not change one actor.
- **JK3MP** · missing. Q3_SetGravity — Event_SetActor rejects multiplayer. No server actor-script path can override scripted gravity and friction.

### Implementation mission-actor-heading

[Override actor heading or facing locks](#scope-mission-actor-heading)

- **JK2SP, JK3SP** · partial · `mission.actor-heading.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. SET_DYAW, SET_DPITCH and SET_LOCKYAW reach Event_SetActor. FormatSpatialSet handles literal angles separately. Script operands and unlock behavior remain narrower than Raven.
- **JK3MP** · missing. Q3_SetAngles — Event_SetActor rejects multiplayer. No server actor-script path can override actor heading or facing locks.

### Implementation mission-actor-name

[Set the displayed actor name](#scope-mission-actor-name)

- **JK2SP** · missing. The actor property whitelist and Event_SetActor lack SET_FULLNAME. Target aliases are not display names.
- **JK3MP** · missing. Q3_SetFullName — Event_SetActor rejects multiplayer. No server actor-script path can set the displayed actor name.

### Implementation mission-actor-relocation

[Relocate an actor or postpone an occupied teleport](#scope-mission-actor-relocation)

- **JK2SP, JK3SP** · partial · `mission.actor-relocation.sp.owner1` · `src/game/jkx/common/script/PropertyEvents.inl:idEntity::Event_SetScriptOrigin`. FormatSpatialSet emits Event_SetScriptOrigin with a humanoid waist correction. Copy-origin and postponed teleport while occupied are not general operations here.
- **JK3MP** · missing. MoveOwner — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can relocate an actor or postpone an occupied teleport. Siege relay activation is independent.

### Implementation mission-actor-senses

[Change hearing and vision thresholds](#scope-mission-actor-senses)

- **JK2SP, JK3SP** · partial · `mission.actor-senses.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. FormatActorSet applies SET_VISRANGE and SET_EARSHOT. Authored horizontal and vertical FOV and vigilance overrides have no equivalent setter here.
- **JK3MP** · missing. Q3_SetEarshot — Event_SetActor rejects multiplayer. No server actor-script path can change hearing and vision thresholds.

### Implementation mission-actor-vitals

[Write current health and armor](#scope-mission-actor-vitals)

- **JK2SP, JK3SP** · partial · `mission.actor-vitals.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. The NPC event accepts positive SET_HEALTH. PlayerEvents accepts SET_ARMOR. The converter rejects zero health and the NPC event lacks the general armor branch.
- **JK3MP** · missing. Q3_SetArmor — Event_SetActor rejects multiplayer. No server actor-script path can write current health and armor.

### Implementation mission-actor-width

[Resize a scripted actor hull](#scope-mission-actor-width)

- **JK2SP, JK3SP** · partial · `mission.actor-width.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::SetActorWidth`. Event_SetActor delegates SET_WIDTH to a cinematic trace hull. SetActorWidth rejects blocked enlargement instead of scheduling InflateOwner.

### Implementation mission-aim-parameters

[Set aim, range or firing intervals](#scope-mission-aim-parameters)

- **JK2SP, JK3SP** · partial · `mission.aim-parameters.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Event_SetActor converts SET_AIM to shot jitter and writes SET_SHOOTDIST. Scripted shot spacing remains outside the accepted fields.
- **JK3MP** · missing. Q3_SetAim — Event_SetActor rejects multiplayer. No server actor-script path can set aim, range or firing intervals.

### Implementation mission-allegiance

[Reassign player and enemy teams](#scope-mission-allegiance)

- **JK2SP, JK3SP** · missing. SetNamedEnemy changes the opponent without modifying playerTeam or enemyTeam. FormatActorSet does not emit either team setter.

### Implementation mission-animation-hold

[Extend a scripted animation hold](#scope-mission-animation-hold)

- **JK2SP, JK3SP** · partial · `mission.animation-hold.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. FormatTimedBodyAnimation and Event_SetActor hold body poses. Academy adds lower hold timing. The translator restricts independent channel requests.

### Implementation mission-animation-query

[Read active actor animations](#scope-mission-animation-query)

- **JK2SP, JK3SP** · missing. FormatCondition supports selected GET fields but does not query current upper, lower or combined actor animation names.
- **JK3MP** · missing. Q3_GetAnimBoth — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can read active actor animations. Siege relay activation is independent.

### Implementation mission-area-portal

[Control area portal adjustment](#scope-mission-area-portal)

- **JK2SP, JK3SP** · missing. FormatBrushSet supplies model and visibility changes without exposing the scripted area-portal adjustment policy.

### Implementation mission-attack-callback

[Fire the attack behavior slot on attack input](#scope-mission-attack-callback)

- **JK2SP, JK3SP** · missing. ActivateBehaviorSlot is called for awake, flee and lost-enemy scripts. Attack and AttackRanged do not invoke an attack behavior slot on fire input.
- **JK3MP** · missing. NPC_CheckAttackScript — Actor script activation is SP-only. The MP weapon path does not fire an NPC attack-script slot on command input.

### Implementation mission-autosave

[Request a checkpoint on target use](#scope-mission-autosave)

- **JK2SP, JK3SP** · partial · `mission.autosave.sp.owner1` · `src/game/jkx/sp/script/Relay.cpp:jkxRelay::Event_UseGo`. Q3Map marks an authored checkpoint relay and Event_UseGo queues saveGame checkPoint. Q3Convert rejects unsupported flags or delay.

### Implementation mission-camera-ownership

[Transfer view control to a cinematic camera](#scope-mission-camera-ownership)

- **JK2SP, JK3SP** · partial · `mission.camera-ownership.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::Event_CameraBegin`. CAMERA ENABLE uses the tagged view and a default 90-degree FOV, with Academy also accepting an empty tag. Untagged Outcast activation is restricted.

### Implementation mission-camera-roll

[Apply camera roll](#scope-mission-camera-roll)

- **JK2SP, JK3SP** · missing. FormatCamera exposes move, pan and zoom but lacks a timed independent roll command. A roll angle within a pan is a different decision.

### Implementation mission-camera-smoothing

[Smooth camera movement over a timed interval](#scope-mission-camera-smoothing)

- **JK2SP, JK3SP** · missing. The camera vector interpolation path has no separately timed CGCam_UpdateSmooth filter.

### Implementation mission-camera-zoom

[Zoom the cinematic camera](#scope-mission-camera-zoom)

- **JK2SP, JK3SP** · partial · `mission.camera-zoom.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::Event_CameraZoom`. FormatCamera emits jkxCameraZoom. Event_CameraZoom validates FOV and duration before calling idCameraView::Zoom. Acceleration-specific commands remain unproven.

### Implementation mission-cleanup-damage

[Remove lingering damaging entities](#scope-mission-cleanup-damage)

- **JK2SP, JK3SP** · missing. RemoveNamedTarget resolves one name. There is no SET_CLEANDAMAGINGENTS traversal over damaging entities in the translator.

### Implementation mission-condition

[Select a conditional ICARUS branch](#scope-mission-condition)

- **JK2SP, JK3SP** · partial · `mission.condition.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:FormatCondition`. WriteIcarusBody selects IF and ELSE branches, including numeric tests through Event_TestFloatVar and limited GET operands. Other operand forms reject conversion.
- **JK3MP** · missing. Q3_Evaluate — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can select a conditional ICARUS branch. Siege relay activation is independent.

### Implementation mission-damage-guards

[Set actor damage permissions](#scope-mission-damage-guards)

- **JK2SP, JK3SP** · partial · `mission.damage-guards.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Actor SET maps invincibility, undying, impact, knockback and pain controls. Heavy-only damage, shields and vampire policy are not covered by this path.
- **JK3MP** · missing. Q3_SetIgnorePain — Event_SetActor rejects multiplayer. No server actor-script path can set actor damage permissions.

### Implementation mission-enemy-orders

[Set enemy locks and attention permissions](#scope-mission-enemy-orders)

- **JK2SP, JK3SP** · partial · `mission.enemy-orders.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Named enemy selection and lock, ignore, look-for-enemies and notarget booleans reach the NPC. Alias failures and mixed order precedence remain unverified.
- **JK3MP** · missing. Q3_SetEnemy — Event_SetActor rejects multiplayer. No server actor-script path can set enemy locks and attention permissions.

### Implementation mission-entity-count

[Change an entity counter](#scope-mission-entity-count)

- **JK2SP, JK3SP** · missing. ScriptRunner counts activations, but the SET dispatcher lacks a runtime entity count setter.
- **JK3MP** · missing. Q3_SetCount — Siege converts objective and relay targets but has no server SET operation to change an entity counter. Fixed fields during conversion are distinct.

### Implementation mission-entity-delay

[Retune entity waits and delayed scripts](#scope-mission-entity-delay)

- **JK2SP, JK3SP** · missing. ScriptRunner reads wait and delay from spawn arguments. A command that rewrites either field during a sequence is missing.
- **JK3MP** · missing. Q3_SetWait — Siege converts objective and relay targets but has no server SET operation to retune entity waits and delayed scripts. Fixed fields during conversion are distinct.

### Implementation mission-equip-item

[Give inventory through a script](#scope-mission-equip-item)

- **JK2SP, JK3SP** · missing. PlayerEvents and FormatActorSet support a limited weapon selection but no general inventory SET_ITEM grant.

### Implementation mission-equip-weapon

[Change equipment through a script](#scope-mission-equip-weapon)

- **JK2SP, JK3SP** · partial · `mission.equip-weapon.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. SET_WEAPON reaches Disarm or EquipBlaster for none, blaster and the Academy pistol. Other scripted weapon IDs fail conversion.
- **JK3MP** · missing. Q3_SetWeapon — Event_SetActor rejects multiplayer. No server actor-script path can change equipment through a script.

### Implementation mission-face-expression

[Drive a scripted facial expression](#scope-mission-face-expression)

- **JK2SP, JK3SP** · missing. UpdateFace supplies automatic actor presentation without a Q3_Face expression and duration command.

### Implementation mission-failure

[Fail a mission and choose status text](#scope-mission-failure)

- **JK2SP, JK3SP** · partial · `mission.failure.sp.owner1` · `src/game/jkx/sp/script/Objectives.inl:idPlayer::SetObjective`. FormatObjective maps a mission failure to SetObjective and FailObjective through a localized failure key. Standalone status text assignment is not established.

### Implementation mission-fire-policy

[Override firing permissions and fire mode](#scope-mission-fire-policy)

- **JK2SP, JK3SP** · partial · `mission.fire-policy.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. The actor setter stores alternate fire, suppression and forced-fire intent. UpdateCinematicFire consumes direct requests, including Academy no-animation fire (95d93b942). General weapon coverage remains pending.
- **JK3MP** · missing. Q3_SetAltFire — Event_SetActor rejects multiplayer. No server actor-script path can override firing permissions and fire mode.

### Implementation mission-freeze

[Freeze or resume an ICARUS owner](#scope-mission-freeze)

- **JK2SP, JK3SP** · missing. idThread::Execute honors global stop_icarus after a story death. It cannot freeze and resume one actor on SET_ICARUS_FREEZE.
- **JK3MP** · missing. Q3_SetICARUSFreeze — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can freeze or resume an ICARUS owner. Siege relay activation is independent.

### Implementation mission-hand-props

[Attach or remove hand props](#scope-mission-hand-props)

- **JK2SP, JK3SP** · partial · `mission.hand-props.sp.owner1` · `src/game/Actor.cpp:idActor::Event_CinematicHandProp`. FormatCinematicHandProp invokes the actor event for recognized props and hands. Arbitrary authored model paths are not accepted.

### Implementation mission-ibi-decoding

[Decode typed IBI blocks](#scope-mission-ibi-decoding)

- **JK2SP, JK3SP** · implemented · `mission.ibi-decoding.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:icarusView_t::DecodeInstruction`. icarusView_t checks the IBI header and decodes typed members for WriteIcarusBody during conversion (48f808091). It does not expose a runtime block editor.
- **JK3MP** · missing. CBlock::AddMember — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can decode typed IBI blocks. Siege relay activation is independent.

### Implementation mission-interface

[Toggle scripted interface visibility](#scope-mission-interface)

- **JK2SP, JK3SP** · missing. The actor property whitelist does not emit SET_INTERFACE. A cinematic camera switch alone does not provide an independent HUD toggle.

### Implementation mission-interpreter-lifetime

[Manage interpreter contexts and handles](#scope-mission-interpreter-lifetime)

- **JK2SP, JK3SP** · partial · `mission.interpreter-lifetime.sp.owner1` · `src/game/jkx/common/script/ScriptRunner.cpp:jkxScriptRunner::Event_Run`. The compiled sequence runs in an idThread rather than CIcarus. Event_Run selects the compiled function and receiver. Sequencer handle lifetime outside that route is unproven.
- **JK3MP** · missing. ICARUS_Instance::Delete — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can manage interpreter contexts and handles. Siege relay activation is independent.

### Implementation mission-interrupt

[Recall an interrupted task](#scope-mission-interrupt)

- **JK2SP, JK3SP** · partial · `mission.interrupt.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::SetActorOwner`. SetActorOwner suspends one inserted receiver callback until return. No general ICARUS task recall is established.
- **JK3MP** · missing. CSequencer::Interrupt — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can recall an interrupted task. Siege relay activation is independent.

### Implementation mission-letterbox

[Animate cinematic letterboxing](#scope-mission-letterbox)

- **JK2SP, JK3SP** · partial · `mission.letterbox.sp.owner1` · `src/game/Player.cpp:idPlayer::EnterCinematic`. Both player definitions inherit player_marine through player_humanoid. EnterCinematic switches cinematic.gui bars by widescreen mode (9453fe45b). The GUI toggles visibility without Raven’s timed alpha fade.

### Implementation mission-location-wait

[Wait for an actor to enter a named location](#scope-mission-location-wait)

- **JK2SP, JK3SP** · missing. Event_GetLocation samples location bounds for IF/GET. SET_LOCATION does not suspend the owner until arrival.

### Implementation mission-loop

[Repeat an ICARUS loop body](#scope-mission-loop)

- **JK2SP, JK3SP** · partial · `mission.loop.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. WriteIcarusBody emits finite, randomized and owner-lifetime loops. Nested constructs still depend on CollectScriptBlocks and supported operands.
- **JK3MP** · missing. CSequencer::CheckLoop — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can repeat an ICARUS loop body. Siege relay activation is independent.

### Implementation mission-lower-animation

[Request a legs-only animation](#scope-mission-lower-animation)

- **JK2SP, JK3SP** · missing. FormatAnimation accepts upper or combined clips. A lower hold timer is not an independent legs-only clip request.
- **JK3MP** · missing. Q3_SetAnimLower — Event_SetActor rejects multiplayer. No server actor-script path can request a legs-only animation.

### Implementation mission-model-playback

[Enable model looping or shader animation](#scope-mission-model-playback)

- **JK2SP, JK3SP** · [W8 playback controls](jkx-world-source-inventory.md#w8-model-playback-controls). The earlier missing setters now translate through `FormatBrushSet`. The receiving entity owns manual frame mode, material clock suppression and the MD3 loop flag independently. [Frame advancement](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_AdvanceModelFrame") samples the loop flag after the terminal interval. Native fixtures passed. Map-level receivers and playback still need live qualification.

### Implementation mission-motion-input

[Force movement input or velocity](#scope-mission-motion-input)

- **JK2SP, JK3SP** · missing. The actor property whitelist lacks direct forwardmove, rightmove and velocity setters. Heading and navigation commands are separate.
- **JK3MP** · missing. Q3_SetVelocity — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can force movement input or velocity. Siege relay activation is independent.

### Implementation mission-movement-orders

[Set pursuit and movement permission flags](#scope-mission-movement-orders)

- **JK2SP, JK3SP** · partial · `mission.movement-orders.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Crouch, forced march, chase, running and flee suppression affect actor control. General lean and all combinations with pending orders remain unproven.
- **JK3MP** · missing. Q3_SetChaseEnemies — Event_SetActor rejects multiplayer. No server actor-script path can set pursuit and movement permission flags.

### Implementation mission-mover-interpolation

[Interpolate and complete mover commands](#scope-mission-mover-interpolation)

- **JK2SP, JK3SP** · partial · `mission.mover-interpolation.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. ID_ROTATE and ID_MOVE emit native mover operations for supported literal and tag forms. Unsupported operand combinations reject translation before task completion.
- **JK3MP** · missing. Blocked_Mover — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can interpolate and complete mover commands. Siege relay activation is independent.

### Implementation mission-named-task

[Group and complete named ICARUS tasks](#scope-mission-named-task)

- **JK2SP, JK3SP** · partial · `mission.named-task.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. WriteIcarusBody resolves local DO tasks, joining supported WAIT cases for voice, body and navigation. General named task groups and completion order remain limited.
- **JK3MP** · missing. CSequencer::AddTaskSequence — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can group and complete named ICARUS tasks. Siege relay activation is independent.

### Implementation mission-named-use

[Invoke a named target as the script owner](#scope-mission-named-use)

- **JK2SP, JK3SP** · partial · `mission.named-use.sp.owner1` · `src/game/jkx/common/script/TargetEvents.inl:idEntity::Event_UseNamedTarget`. ID_USE calls Event_UseNamedTarget which forwards this actor to ActivateNamedTargets. The special player AT-ST use route is not established.
- **JK3MP** · missing. Q3_Use — Event_UseNamedTarget rejects MP. Siege target chains activate objectives independently of ICARUS task ownership (4810a7b07).

### Implementation mission-objective-reset

[Clear the objective collection](#scope-mission-objective-reset)

- **JK2SP, JK3SP** · implemented · `mission.objective-reset.sp.owner1` · `src/game/jkx/sp/script/Objectives.inl:idPlayer::SetObjective`. FormatObjective emits the clear-all action. Event_Objective forwards it to SetObjective to clear the active campaign objective set.

### Implementation mission-player-lock

[Gate player input and weapon access](#scope-mission-player-lock)

- **JK2SP, JK3SP** · partial · `mission.player-lock.sp.owner1` · `src/game/jkx/script/PlayerDispatch.inl:idPlayer::Event_SetActor`. FormatActorSet and PlayerEvents write script_player_locked and lock_player_weapons separately. Player and saber controls consume them. Complete weapon coverage is unconfirmed.

### Implementation mission-power-limits

[Apply script Force ranks and prohibitions](#scope-mission-power-limits)

- **JK2SP, JK3SP** · partial · `mission.power-limits.sp.owner1` · `src/game/jkx/script/PlayerDispatch.inl:idPlayer::Event_SetActor`. SET maps player Force ranks and Academy-only powers. NPC flags restrict Force, mind tricks and acrobatics. Arbitrary NPC rank changes remain unverified.
- **JK3MP** · missing. Q3_SetForcePowerLevel — Event_SetActor rejects multiplayer. No server actor-script path can apply script Force ranks and prohibitions.

### Implementation mission-prisoner-count

[Update prisoner progress on variable writes](#scope-mission-prisoner-count)

- **JK3SP** · missing. Event_FloatVar stores variable changes without a PrisonerObjCheck side effect on the matching prisoner counter.

### Implementation mission-property-dispatch

[Dispatch SET by property type](#scope-mission-property-dispatch)

- **JK2SP, JK3SP** · partial · `mission.property-dispatch.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. WriteIcarusBody dispatches SET by field and accepted operand shape to typed formatters. Unrecognized commands stop conversion rather than reaching a generic setter.
- **JK3MP** · missing. Q3_Set — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can dispatch SET by property type. Siege relay activation is independent.

### Implementation mission-random

[Draw a random ICARUS operand](#scope-mission-random)

- **JK3SP** · partial · `mission.random.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::Event_Random`. FormatCondition and random waits use inherited sys.random, which scales gameLocal.random.RandomFloat by the requested range. General random operand coverage is narrower.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `mission.random.sp.owner2` · `src/game/script/Script_Thread.cpp:idThread::Event_Random`. The ICARUS writer lowers random waits and conditions to inherited sys.random scaling. Arbitrary operands at every task argument remain unverified.
- **JK3MP** · missing. ICARUS audit and translation can emit campaign code. The Academy MP arena path reads .arena, .wnt and Siege data without binding a server task evaluator for random operands or timed WAIT draws. Native gameplay random draws have no ICARUS task consumer.

### Implementation mission-render-flags

[Set actor visibility and lighting policy](#scope-mission-render-flags)

- **JK2SP, JK3SP** · partial · `mission.render-flags.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Actor SET supports fill light on equipped actors and Academy culling overrides. These gates do not cover every authored render property.

### Implementation mission-retarget

[Rewrite entity targets and aliases](#scope-mission-retarget)

- **JK2SP, JK3SP** · missing. FormatNamedTarget handles view, look, watch and capture targets, not runtime rewriting of targetname, target2, pain or removal aliases.
- **JK3MP** · missing. Q3_SetRemoveTarget — Siege converts objective and relay targets but has no server SET operation to rewrite entity targets and aliases. Fixed fields during conversion are distinct.

### Implementation mission-roff-event

[Dispatch MP ROFF notetrack cues](#scope-mission-roff-event)

- **JK2MP** · missing. G_ROFF_NotetrackCallback — idMover::Event_StartRoff rejects MP. No server notetrack callback dispatches cues for JK2MP moving entities.
- **JK3MP** · missing. G_ROFF_NotetrackCallback — idMover::Event_StartRoff rejects MP. No server notetrack callback dispatches cues for JK3MP moving entities.

### Implementation mission-script-association

[Associate script owners with entities](#scope-mission-script-association)

- **JK2SP, JK3SP** · partial · `mission.script-association.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::SetActorOwner`. AFFECT uses FindAffectReceiver and SetActorOwner to bind callbacks. This covers the active receiver rather than all entity association and removal hooks.
- **JK3MP** · missing. ICARUS_AssociateEnt — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can associate script owners with entities. Siege relay activation is independent.

### Implementation mission-script-registry

[Register and precache script dependencies](#scope-mission-script-registry)

- **JK2SP, JK3SP** · partial · `mission.script-registry.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:LinkIcarusRun`. LinkIcarusRun resolves compiled dependencies and binds nested script functions before playback. Dynamic registration of arbitrary script names is not established.
- **JK3MP** · missing. ICARUS_GetIDForString — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can register and precache script dependencies. Siege relay activation is independent.

### Implementation mission-sequence-dispatch

[Execute nested sequences and restore continuations](#scope-mission-sequence-dispatch)

[XL2 nested task calls](#xl2-nested-task-calls) supersedes the earlier SP and MP findings below. The converter keeps this decision at the shared import boundary because both campaigns and Academy arena scripts use the same return semantics.

- **JK2SP, JK3SP** · partial · `mission.sequence-dispatch.sp.owner1` · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody`. WriteIcarusBody emits direct calls for linked RUN destinations, preserving the owner. Nested calls from task bodies are rejected.
- **JK3MP** · missing. CSequence::AddChild — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can execute nested sequences and restore continuations. Siege relay activation is independent.

### Implementation mission-sequence-flush

[Flush queued sequences](#scope-mission-sequence-flush)

- **JK2SP, JK3SP** · partial · `mission.sequence-flush.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::FlushActorCallbacks`. ID_FLUSH emits Event_FlushActor for supported receiver contexts. FlushActorCallbacks ends earlier callbacks, while task-body and branch forms reject conversion.
- **JK3MP** · missing. CSequencer::CheckFlush — Event_FlushActor rejects MP, leaving no actor queue flush for the server sequencer.

### Implementation mission-server-aggression

[Write MP NPC aggression](#scope-mission-server-aggression)

- **JK3MP** · missing. Q3_SetAggression — Event_SetActor rejects multiplayer. No server actor-script path can write MP NPC aggression.

### Implementation mission-server-variables

[Resolve server script variables](#scope-mission-server-variables)

- **JK3MP** · missing. Q3_GameSideCheckStringCounterIncrement — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can resolve server script variables. Siege relay activation is independent.

### Implementation mission-speech-policy

[Apply actor speech permissions](#scope-mission-speech-policy)

- **JK2SP, JK3SP** · partial · `mission.speech-policy.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. Actor SET supports alert and combat speech suppression and no-response. The general greet-allies setter is outside the translated list.
- **JK3MP** · missing. Q3_SetAlertTalk — Event_SetActor rejects multiplayer. No server actor-script path can apply actor speech permissions.

### Implementation mission-squad-permission

[Change script permission to join groups](#scope-mission-squad-permission)

- **JK2SP** · partial · `mission.squad-permission.sp.owner1` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. FormatActorSet stores no_groups on the NPC. Full propagation into existing squad membership during a live order remains unconfirmed.

Additional variants reviewed against `2909bd671`

- **JK3SP** · partial · `mission.squad-permission.sp.owner2` · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor`. FormatActorSet accepts SET_NO_GROUPS and Event_SetActor writes no_groups for TrooperThinkJK3. Immediate removal from an active squad under an existing order is unconfirmed.

### Implementation mission-subtitle-policy

[Override subtitle permission](#scope-mission-subtitle-policy)

- **JK2SP, JK3SP** · missing. Voice playback supplies subtitle cues but FormatActorSet lacks the per-actor SET_USE_SUBTITLES override.

### Implementation mission-task-dispatch

[Schedule and retire individual script commands](#scope-mission-task-dispatch)

- **JK2SP, JK3SP** · partial · `mission.task-dispatch.sp.owner1` · `src/game/script/Script_Thread.cpp:idThread::Execute`. Generated commands run in native script threads with wait and completion logic. Owner interruption and stop_icarus alter dispatch, without a complete CTaskManager equivalent.
- **JK3MP** · missing. CTask::CTask — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can schedule and retire individual script commands. Siege relay activation is independent.

### Implementation mission-text-display

[Send scripted text and select colors](#scope-mission-text-display)

- **JK2SP, JK3SP** · missing. ID_PRINT formats sys.println for diagnostics. Center, scroll and independent scripted text colors are not supplied by that route.
- **JK3MP** · missing. Q3_CenterPrint — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can send scripted text and select colors. Siege relay activation is independent.

### Implementation mission-time-scale

[Scale scripted time](#scope-mission-time-scale)

- **JK2SP, JK3SP** · missing. FormatActorSet does not alter the simulation time scale. Local Force Speed is a separate mechanic.
- **JK3MP** · missing. Q3_SetTimeScale — jkxScriptRunner rejects MP. No alternate server ICARUS dispatch can scale scripted time. Siege relay activation is independent.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review mission-actor-stats

- **JK2SP, JK3SP** · Verify threshold callbacks during linked fights · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor` · `mission.actor-stats.sp.1`. Event_SetActor changes scripted protection, and idAI::ActivatePainBehavior dispatches actor_pain_function. A pain callback alone does not establish correct threshold ordering while a linked actor survives lethal damage. [Prior evidence](#scripted-actor-stats)

### Review mission-insert-navigation

- **JK3SP** · Verify suspended receiver continuation after nested waits · partial · `src/tools/q3converter/Q3Icarus.cpp:InsertedNavGoal` · `mission.insert-navigation.sp.1`. InsertedNavGoal resolves the literal goal. SetActorOwner records interrupted and interrupting thread IDs, Execute suppresses the paused thread and thread destruction clears its interrupt. Continuation after nested waits still needs a receiver trace. [Prior evidence](#academy-inserted-navigation)

### Review mission-skip-flush

- **JK3SP** · Check cleanup across a live cinematic skip · partial · `src/tools/q3converter/Q3Icarus.cpp:WriteIcarusBody` · `mission.skip-flush.sp.1`. Generated FLUSH calls Event_FlushActor and FlushActorCallbacks ends non-current receiver threads and cancels execution events. The translated null voice stop and continued receiver still need a live skip trace. [Prior evidence](#academy-skip-cancellation)

### Review mission-model-frames

- **JK2SP, JK3SP** · Verify authored switch animation and following activation in game · partial · `src/game/jkx/common/script/PropertyEvents.inl:idEntity::Event_SetBrushFrame` · `mission.model-frames.sp.1`. Event_SetBrushFrame writes brush shader channels or the model MD3 frame. Event_AdvanceModelFrame schedules 50 ms steps until anim_end. Model progression is present but subsequent switch activation has no live trace. [Prior evidence](#scripted-model-frames)

### Review mission-scripted-movement

- **JK2SP, JK3SP** · Check actual launch and landing after script relocation · partial · `src/game/jkx/ai/NPC.cpp:jkxNPC::Event_SetActor` · `mission.scripted-movement.sp.1`. jkxNPC launches using ScriptJumpVelocity and Event_SetScriptOrigin adjusts humanoid origin. Only Academy player relocation resets fall_departure and an active jump_start_height. Live landing and trigger order still require a launched receiver. [Prior evidence](#scripted-movement-safeguards)

### Review mission-forced-pull

- **JK3SP** · Check receiver displacement and subsequent door activation · partial. PullActorsJK3 traces directly at ranks one and two and checks a visible cone at rank three. The shared impulse bypasses resistance while preserving teammate protection in combat. The switch remains an independent script USE. Item, missile and mover handling is outside this actor path. [Prior evidence](#academy-companion-pull)

### Review mission-display-hilt

- **JK3SP** · Verify spawned actors and hand transforms during getdown · partial · `src/game/Actor.cpp:idActor::Event_CinematicHandProp` · `mission.display-hilt.sp.1`. Event_CinematicHandProp validates the hand, converted model and current attachment before spawning the held prop. The getdown actors and actual world transforms need observation in the scene. [Prior evidence](#academy-unlit-cinematic-hilt)

### Review mission-spawn-loops

- **JK3SP** · Observe actor death interrupting a linked spawn loop · partial · `src/tools/q3converter/Q3Icarus.cpp:LinkIcarusRun` · `mission.spawn-loops.sp.1`. WriteIcarusBody emits owner validity and positive-health checks at loop and command boundaries for the linked spawn root. A death while suspended in a wait still needs an observed cancellation trace. [Prior evidence](#academy-spawn-loop-ownership)

### Review mission-signal

- **JK3SP** · Preserve an unconsumed signal across a save · implemented · `src/game/jkx/common/script/AffectEvents.inl:idEntity::Event_ScriptSignal` · `mission.signal.sp.1`. Event_ScriptSignal stores the case-encoded latch on world spawnArgs until deletion by a successful consumer. idEntity::Save and Restore write and read that dictionary, preserving outstanding names by construction. A pending-at-save gameplay test remains separate. [Prior evidence](#yavin-script-dispatch-and-waits--2026-12-12)
- **JK3MP** · missing. The native EV_ScriptSignal handler in AffectEvents.inl exits on gameLocal.isMultiplayer before even constructing its icarus_signal_ key. Neither an MP world latch nor an MP task save/restore path receives the signal. Q4 idEntity::SetSignal registers thread callbacks instead. [Prior evidence](#mission-signal)

### Review mission-voice

- **JK2SP, JK3SP** · Match retail voice attenuation and mix · partial · `src/game/Entity.cpp:idEntity::Event_StartSoundShader` · `mission.voice.sp.2`. Event_StartSoundShader applies the 768–2018 range to implicit voices, bypasses occlusion and leaves global and explicit ranges to the shader. The fast-forward path returns zero (e5d25f5e0). Muted cues establish no mix equivalence. [Prior evidence](jkx-mission-source-inventory.md)

### Review mission-roff

- **JK2SP** · Deliver all notetracks · missing. UpdateRoff applies indexed transforms and completion state, but no G_RoffNotetrackCallback dispatch accompanies the clip frame advance. The special hall break only observes completion. [Prior evidence](#mission-roff)

### Review mission-task-save

- **JK2SP** · Resume every pending callback after reload · partial · `src/game/script/Script_Thread.cpp:idThread::Restore` · `mission.task-save.sp.2`. idThread::Restore reads actor ownership, interrupted and interrupting thread IDs and the ICARUS marker alongside interpreter state. Resuming all per-actor callbacks after their receiver or event changes remains unqualified. [Prior evidence](#mission-task-save)

### Review mission-captions

- **JK2SP** · Cancel every cue correctly across camera changes · partial · `src/game/PlayerView.cpp:idPlayerView::SingleView` · `mission.captions.sp.review1`. SingleView draws playback cues from the sound world through DrawSubtitles. Stopping a voice can end its cue. Neither the two-cue query nor the cached text reset establishes cancellation of every active line when a camera changes. [Prior evidence](#mission-captions)
- **JK3SP** · Cancel every cue correctly across camera changes · partial · `src/game/PlayerView.cpp:idPlayerView::SingleView` · `mission.captions.sp.review2`. SingleView draws playback cues from the sound world through DrawSubtitles. Stopping a voice can end its cue. Neither the two-cue query nor the cached text reset establishes cancellation of every active line when a camera changes. [Prior evidence](#mission-captions)

### Review mission-guilt-deadline

- **JK2SP, JK3SP** · Resolve the delayed penalty for killing a protected ally · partial · `src/game/Player.cpp:idPlayer::Event_GuiltDeath` · `mission.guilt-deadline.sp.review1`. ReactToPainSource can stop ICARUS and arm the player penalty after friendly aggression. Event_GuiltDeath kills a living player, delays respawn 2 s and strips allied AI undying while capping health to 5–40. The trigger is not a general protected-ally death hook. [Prior evidence](#scope-mission-guilt-deadline)

### Review mission-key-drop

- **JK2SP** · Transfer mission key identity to a stationary drop · partial · `src/game/ai/AI.cpp:idAI::Killed` · `mission.key-drop.sp.review1`. idAI::Killed spawns the actor’s def_security_key eight units above its origin. Converted Kejim officers supply separate goodie and security definitions, without general message transfer, clearing and explicit stationary trajectory setup. [Prior evidence](#scope-mission-key-drop)
- **JK3SP** · missing. Academy G_DropKey selects by message, transfers the identity and clears the donor. idAI::Killed instead spawns an explicitly named def_security_key. ReadAcademyScenery emits no such donor and the post_goodie_key binding in Q3Convert belongs to Kejim. No message-to-drop route exists for Academy. [Prior evidence](#scope-mission-key-drop)

### Review mission-pilot-quota

- **JK3SP** · Limit trigger admission by active pilot count · missing. Pilot approach and traffic decisions use a per-NPC pilotVehicle reservation. Trigger activation has no Pilot_ActivePilotCount admission check, so reservation does not enforce the retail script quota. [Prior evidence](#scope-mission-pilot-quota)

### Review mission-victory-callback

- **JK2SP, JK3SP** · Offer the kill to the victory script before default reactions · missing. idAI::Killed calls RecordOpponentDeath and the victim death callback. The Jedi gloat and victory voice branch offers no BSET_VICTORY callback to the winner first. [Prior evidence](#scope-mission-victory-callback)
- **JK3MP** · Offer the kill to the victory script before default reactions · missing. MP worldspawn bypasses converted campaign scripting. Neither the multiplayer kill path nor RecordOpponentDeath offers the winner a G_CheckVictoryScript callback before ordinary feedback. [Prior evidence](#scope-mission-victory-callback)

### Review mission-academy-force-ranks

- **JK3SP** · Apply Academy-only scripted Force ranks · partial · `src/game/jkx/script/PlayerDispatch.inl:idPlayer::Event_SetActor` · `mission.academy-force-ranks.sp.review1`. FormatActorSet accepts Academy ranks. idPlayer::Event_SetActor resolves ForceRankJK3, writes integral 0–3 levels and stops effects on zero. The analogous NPC setter only accepts the scripted pull rank. Player notification and full NPC Q3_SetForcePowerLevel behavior are not established. [Prior evidence](#reverse-mission-academy-force-ranks)

### Review mission-camera-destruction

- **JK2SP, JK3SP** · Fire camera destruction targets and release the viewer · missing. Camera ownership can be released by script. The converted closetarget and target4 outputs are wired for movers, with no camera_die route that clears a matching viewer and activates the authored destruction chain. [Prior evidence](#reverse-mission-camera-destruction)

### Review mission-crystal-property

- **JK2SP** · Set a scripted prop scale · partial · `src/game/jkx/common/script/PropertyEvents.inl:idEntity::Event_CrystalProperty` · `mission.crystal-property.sp.review1`. FormatCrystalProperty permits the moving cinematic crystal value 0.25. Event_CrystalProperty records the truncated legacy integer without changing modelScale. This recovers the Outcast crystal assignment only. [Prior evidence](#reverse-mission-crystal-property)
- **JK3SP** · Set a scripted prop scale · missing. FormatCrystalProperty accepts a Kejim-specific moving crystal and exact value. The runtime requires a cinematic_crystal ROFF mover, leaving generic Academy SET_SCALE unsupported. [Prior evidence](#reverse-mission-crystal-property)
- **JK3MP** · Set a scripted prop scale · missing. Event_CrystalProperty rejects multiplayer and only stores an SP legacy integer. No ICARUS path updates replicated client or entity iModelScale percentages. [Prior evidence](#reverse-mission-crystal-property)

### Review mission-location

- **JK2SP, JK3SP** · Read the current scripted location · implemented · `src/game/jkx/common/script/AffectEvents.inl:idEntity::Event_MatchLocation` · `mission.location.sp.review1`. [Campaign location volumes](jkx-world-source-inventory.md#w8-campaign-location-volumes) now support first-contact queries on boxes, additional brush planes and unions in both SP titles. [Location comparisons](jkx-world-source-inventory.md#w8-location-comparisons) now distinguish failed queries and compare names case-insensitively. All 28 surveyed uses compare literal labels. Dynamic operands remain unsupported. [Prior evidence](#reverse-mission-location)

### Review mission-loop-sound

- **JK2SP, JK3SP** · Assign or stop a scripted sound loop · partial · `src/game/jkx/common/script/PropertyEvents.inl:idEntity::Event_LoopSound` · `mission.loop-sound.sp.review1`. FormatLoopSound translates NULL to an empty sample. Event_LoopSound stops ambient for empty input and starts a looping shader otherwise. NONE is not a second clear token as in Q3_SetLoopSound. [Prior evidence](#reverse-mission-loop-sound)
- **JK3MP** · Assign or stop a scripted sound loop · missing. Event_LoopSound rejects MP. No Academy MP script path clears loopIsSoundset or selects the looping sample on the network actor. [Prior evidence](#reverse-mission-loop-sound)

### Review mission-named-kill

- **JK2SP, JK3SP** · Kill a scripted victim · implemented · `src/game/jkx/common/script/TargetEvents.inl:idEntity::Event_Kill` · `mission.named-kill.sp.review1`. WriteIcarusBody emits jkxKill. Event_Kill resolves self, AI enemy or first named actor or entity, rejects dead or world victims, sets zero health and invokes Killed with the former health. This confirms the scripted death request only. [Prior evidence](#reverse-mission-named-kill)
- **JK3MP** · Kill a scripted victim · missing. MP is rejected before Event_Kill resolves victims. Native match death processing alone does not provide the Q3_Kill command. [Prior evidence](#reverse-mission-named-kill)

### Review mission-named-removal

- **JK2SP, JK3SP** · Remove scripted targets without combat death · partial · `src/game/jkx/common/script/TargetEvents.inl:idEntity::Event_RemoveNamedTarget` · `mission.named-removal.sp.review1`. WriteIcarusBody rejects REMOVE enemy. Event_RemoveNamedTarget supports self and all matching source_targetname entities, hides actors and delays deletion 500 ms for actors and 100 ms otherwise. Players and world are protected. [Prior evidence](#reverse-mission-named-removal)
- **JK3MP** · Remove scripted targets without combat death · missing. Event_RemoveNamedTarget explicitly rejects MP before receiver resolution, with no MP ICARUS route for hiding and scheduling removal. [Prior evidence](#reverse-mission-named-removal)

### Review mission-runner-switch

- **JK2SP** · Replace the use callback at runtime · partial · `src/game/jkx/common/script/ScriptRunner.cpp:jkxScriptRunner::Event_SetUseScript` · `mission.runner-switch.sp.review1`. FormatUseScriptSwitch accepts a finite set of names. The runner validates alternate_use_script and Event_Use observes the selection. NPC replacement separately recognizes Jan busy. Arbitrary BSET_USE replacement is unsupported. [Prior evidence](#reverse-mission-runner-switch)
- **JK3SP** · Replace the use callback at runtime · missing. The runner requires allow_use_script_switch and a converted alternative. FormatUseScriptSwitch recognizes Kejim callbacks, without general Academy callback lookup. [Prior evidence](#reverse-mission-runner-switch)
- **JK3MP** · Replace the use callback at runtime · missing. The runner switch explicitly rejects multiplayer. Worldspawn bypasses the campaign scripts so there is no replacement of the Siege actor use callback by this route. [Prior evidence](#reverse-mission-runner-switch)

### Review mission-score-start

- **JK2SP, JK3SP** · Start authored map music · partial · `src/game/jkx/sp/script/Score.cpp:StartMapScore` · `mission.score-start.sp.review1`. Worldspawn schedules StartMapScore for a campaign title. The map or score_map selects music_ or music_jk3_ profiles (e8c93c103), with no score if absent. This covers profile playback rather than arbitrary CS_MUSIC pairs. [Prior evidence](#reverse-mission-score-start)
- **JK2MP, JK3MP** · Start authored map music · missing. idWorldspawn::Spawn schedules score only for CampaignTitle then exits for JKX multiplayer. The script music event does not parse the map intro and loop pair at client startup. [Prior evidence](#reverse-mission-score-start)

### Review mission-score-threat

- **JK2SP, JK3SP** · Switch combat music from nearby threats · partial · `src/game/jkx/sp/script/Score.cpp:jkxScore::HostileThreat` · `mission.score-threat.sp.review1`. DynamicMusicUpdate selects action or explore via HostileThreat for active visible team-1 AI within 2048 units in player PVS facing player or ally threats. This does not reproduce the full retail danger tally including low player health. [Prior evidence](#reverse-mission-score-threat)

### Scripted animation reads and lower channel

Outcast 85f5846 and Academy d71d53e register SET_ANIM_BOTH in Q3_GetString. Both Q3_GetAnimBoth implementations require two valid channels and deliberately return the legs on disagreement. OpenJK keeps this behavior. The native translator compares a literal on either side using the receiver's current clip. Invalid reads fail both equality and inequality. The existing independent legs setter from 289a94f63 also supersedes the earlier missing lower-animation finding.

Release converter tests pass in both source modes. These results cover literal comparisons. Indirect GET-to-GET expressions and reverse aliases need separate translation support. MP has no corresponding actor script dispatcher.

### Script receiver lifetime

Retail target_scriptrunner selects the runner or activator as the receiver. The 654019771d path assigned a receiver only to AI actors. With child inheritance from ac9cd2c49 and removal cleanup from e5913fde5, that left direct non-AI callbacks outside cleanup. Both campaigns now propagate the actual receiver's spawn ID into RunTargetScript. Removing the runner cancels its own task tree while retaining work on a surviving activator. This does not implement arbitrary parallel DO recall or Academy MP ICARUS.

### Independent animation owners

Both campaigns now use the same upper and lower timers for players and NPCs. A request on one part can finish without cancelling a different part. Academy rejects protected poses channel by channel. The translator waits on the requested deadlines. Navigation retains movement ownership during upper-only requests in both command orders. Lower and full-body movement still compete for the same legs.

On 5C4821EFBD88 the mixed test preserved poses, navigation, independent waits and callbacks through reload, then failed the damage assertion. Both actors stayed in BOTH_STAND1 after its deadline. They were already in reach of the second goal, so no move ended to restart their tactics. The corrected ordinary animation completion returns control independently of travel. Cinematic orders retain ownership. E0277BEA924D passed the unchanged damage check with the resident going from 50 to -102 HP. The same process retained Jaden's separate WALK1 and RUN1 through reload and exercised Kyle's separate releases on Pit. Pit and Pit2 started with 0 and 100 armor.

The direct receiver test passed on Pit and Yavin1b after correcting a mixed entity and scalar expression in the fixture. The removed runner's observer woke, its callbacks stayed cancelled, and the activator's child and parent each completed once after restore.

### Receiver return chain

Raven Sequencer.cpp Run (85f5846 and d71d53e8) recalls the active task and links the current sequence as the return point. OpenJK retains that chain. RunTargetScript now uses the receiver's SP return chain for direct callbacks. Removing the runner cannot orphan a player-owned sequence. The save fixture exercises repeat activation and two runners using one activator. This does not yet restart an authored timed WAIT on recall or model all detached parallel task groups.

### Recalled WAIT duration

The native translator distinguishes literal and random ICARUS WAIT from playback deadlines. A returning receiver checks the suspended interpreter's saved syscall and uses its original elapsed interval. Each interruption resets the time origin and deadline together. No new save fields or multiplayer data are needed. Rebuilt scripts can change the compiled-program checksum for existing saves.

The script fixture interrupts the same wait twice, including across reload. Untagged sys.wait, ROFF and dialogue deadlines remain control cases. Parameter expressions still need reevaluation on recall. The Yavin opening also requires native linking of its four actor loops before script-only publication.

Both Pit and Yavin1b passed the repeated recall fixture on 10214394E655, including the sampled duration bound after the third callback returned. Both runs also checked task cancellation and exactly one media completion per request.

### Script-only regeneration

The opening now uses the native linker for script-only refresh, with a single main and checked spawn callbacks. The original actor loop commands are shared with initial conversion. Refresh regenerated 14 Yavin1 callbacks plus four linked student scripts, 32 Yavin1b callbacks and 24 Academy1 callbacks. The Kejim Post and Base script-only refreshes also passed their source and ownership checks. Geometry, grids and AAS were left in place.

### Receiver parameter waits

Both SP CTaskManager::Wait implementations resample a GET while retaining a sampled RANDOM duration. The converter emits a receiver event instead of evaluating a scalar once. The existing interpreter event and saved execution timestamp keep the owner and original deadline basis. Recall restarts the clock. Invalid parameters terminate the translated path. No new save field or MP dispatch. Detached task groups still need independent comparison.

The first Pit save exposed 28 live bytes against a recorded maximum of 20. Both Push paths now account for retained event arguments before saving. Restore validation is unchanged. DLL 73EBB807594B passed jkx_task_restore on Pit and Yavin1b, including saved INSERT, resumed parameter change from 2200 to 500 ms, one completion, nested joins, removal and independent media deadlines. Kejim Post was relinked without altering its map.

### Receiver and worker lifetimes

Raven CheckDo issues commands on a sequencer and keeps task completion handles. Only a blocking wait prevents progress. Kejim Post has five translated worker launches and Kejim Base has four. One Post sequence starts HEADTILTLSTART, waits two seconds and then starts HEADTILTLSTOP. No detached DO occurs in the staged Academy scripts.

Q4 program startup and compilation own the code. Init and GetThread assign and resolve handles. JKX associates each receiver and its workers with a spawn ID. INSERT suspends the receiver or the deepest explicitly joined same-actor worker. An unjoined worker may complete while the receiver is interrupted. FLUSH, actor deletion and stop_icarus still recognize descendants. Restart deletes threads before clearing map definitions. Old saves whose live children carry the previous sequence flag retain that interpretation until the child finishes. No field was added.

Both staged SP campaigns passed the nested receiver save and reload fixture. For each title the cancelled worker stayed cancelled, the independent observer completed, the surviving leaf completed before branch and root, then the interrupted chain returned in inner, middle, outer order. The delayed completion fired once.

### Checkpoint Use order

At 72cb19a7b, 5717e727b and 23a03b78d the checkpoint relay bypassed the ordinary Use callback and issued an immediate save. Raven's target_autosave_use in both games starts BSET_USE, prints a localized notice and waits two command frames. The native map writer now retains the optional linked callback and the SP relay follows that order. The source warns that checkpoints during dialogue may stutter. JKX preserves the native Q4 checkpoint storage and save eligibility policy. Ordinary triggered checkpoints in Kejim Post and Yavin1b have no linked Use function, so existing converted maps keep working.

Outcast 85f5846 used auto* and OpenJK uses auto. Academy d71d53e also guarded the initial client autosave for ten seconds. OpenJK removed that guard. The Q4 level-start save has its own lifecycle, independent of the explicit target request reviewed here. Arbitrary relay flags and extra delay remain unsupported by the Outcast converter.

On 4BA209B9535E, a literal console wait of two could expire before the next game tick. Pit replayed the pending callback after loading. The relay now posts a native event for the second simulation frame. On 9D3EFB57A9A8 the instrumented Use callback ran once and its unique value returned on load in Pit slot zero and Yavin1b slot one. Yavin1b also created its own slot zero checkpoint. The fixture reserves separate time for the native write job and restored script tick. It refuses to overwrite existing slots. This qualifies the explicit target request, independent of automatic level-start policy.

### Suspended student lifetime

The root loop linked by 2a5082198 and 2d667aee6 checks both actor validity and health before dispatching its next task. The first run of jkx_spawn_loops.py removed the killed cinematic body immediately because it had no removeDelay. The fixture now sets that actor's normal corpse lifetime to 15 seconds, longer than the first 2.5–6 second wait.

On 474FF51E42E3 all three test students suspended at the same authored Yavin1 wait. Removal retired thread 17 immediately. Thread 16 remained asleep with its owner present at zero health, then exited before issuing the next animation. Only the living control, thread 18, advanced to the next wait after TALK1. This covers the linked spawn root. It does not impose positive-health checks on unrelated nested script loops.

### Scripted facial deadlines

The pinned Q3_Face implementations at 85f5846 and d71d53e accept seven operations. In Outcast, cinematic10, 15, 19, 20, 21, 24 and 33 contain nine closes, eight opens and one normal reset. Eye commands use 1 and -1 as sentinels. SET_FACENORMAL applies hold time only to the Outcast frown deadline. In Academy, SET_FACEBLINK leaves the previous expression selected and SET_FACEBLINKFROWN holds both timers. OpenJK's later smile, glad, happy and shocked extensions are separate. No Academy campaign or staged Kejim script requires this refresh.

Both SP dialects preserve facial holds in seconds through jkxSetActor. The receiving actor selects independent Outcast timers or Academy's combined expression timer. Ordinary channel holds, speech, callbacks and NPC behavior dispatch retain their existing owners. Cosmetics use the actor's local random stream and the existing saved dictionary. No multiplayer callback or wire change is involved.

The first native fixture rejected the opening command at offset 8 in both dialects. AsciiEqual folds only its input. Lowercase comparison constants repaired NULL and DEFAULT recognition. TestIcarusFace checks seven translated commands per dialect, both eye sentinels and fractional seconds.

Release EE1556364104 passed the four native fixtures. Run jkx_characters.py with --expressions jk2 or --expressions jk3 and the usual --q4 root. On Pit2, Kyle and Tavion both closed and reopened their eyes by deadline, held for 2,500 ms and scheduled frown resets 12,326 and 9,772 ms ahead. Yavin1b Jaden and an Academy Kyle fixture held the same duration within 1 ms. The two normal resets requested new auxiliary expressions 6,453 and 7,955 ms ahead. The independent voice replay still recorded 14 moving jaw samples during BOTH_A3_SPECIAL. These tests invoke script events directly and check actor timers. They do not qualify the seven complete Outcast cinematics.

### W8 arriving story state

An Academy campaign world may replace the tier saved by jkxCampaign::Store. RestorePersistantInfo reads it before jkxCampaign::Open computes the next pending story. Exit increments remain in RecordExit. See [world defaults](jkx-world-source-inventory.md#w8-academy-world-story-override).

### W8 fighter receivers

Outcast 85f5846 Q3_Interface.cpp Q3_GetFloat and Academy d71d53e8 Q3_Interface.cpp read the current entity count. OpenJK retains that decision. [Event_GetCount](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_GetCount") uses counter_remaining even when zero and falls back to the authored count. Academy SET_DAMAGEENTITY passes the receiver as both attacker and inflictor. [Event_DamageEntity](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_DamageEntity") uses ordinary damage callbacks. The shipped SET_COLLIDABLE_ROFFS token lacks a setter in both Academy sources. The translator records that fact without changing collision.

[`TaskChannels`](../../src/tools/q3converter/Q3Icarus.cpp "TaskChannels") (formerly `SynchronousTask` and `IsDispatchTask`) accepts direct variable writes and remote dispatches. Waiting stays on the receiver. Academy root loops outside actor patrols require an unconditional positive wait at entry. Camera shake samples both ranges at execution time and truncates duration at the native millisecond boundary. Actor callback cancellation excludes the executing thread. Existing conditions for voice, alignment, navigation, fade and actor animations remain independent of these branches.

See [Byss translation evidence and pending checks](jkx-world-source-inventory.md#w8-academy-fighter-tasks).

### W8 static navigation tag consumers

Both SP translators route tagged origin, angle and rotation requests through [the shared static tag lookup](jkx-world-source-inventory.md#w8-script-lookup-of-navigation-tags). Camera pan and travel accept marker destinations without making the marker the active camera. Mover duration, task completion and actor movement goals retain their existing owners. Check the tagged origin translator fixture and the Pit and Yavin1b switch test at W9.

### W8 scripted enemy team

FormatActorSet converts TEAM_FREE, TEAM_PLAYER and TEAM_ENEMY for both SP dialects. Unknown teams fail translation. A non-client runner can finish the team setter and remain suspended on a missing parameter table across a save. Other actor setters retain their existing dispatch. See the [world runner evidence](jkx-world-source-inventory.md#w8-world-runner-parameter-waits).

### W8 dynamic music ownership

Both SP script dialects already pass DM_BOSS to the active controller. It now resolves the optional cue from the selected profile, retaining ordinary transition timing when the cue is absent. See [boss score priority and checks](jkx-world-source-inventory.md#w8-boss-score-priority).

### W8 Academy arena receiver tasks

Only the Academy MP server compiles a map script marked by arena_script. It skips campaign main and progression. The receiver owns its use thread, including waits and interrupted callbacks, until entity removal. This follows the return sequence in Raven d71d53e8 codemp/icarus/sequencer.cpp 308–324. See [world authority and pending network checks](jkx-world-source-inventory.md#w8-arena-use-authority). Standalone script runners with count, delay and activator ownership remain separate.

### W8 receiver-owned switches

CTaskManager::Use in both SP releases evaluates GET on the owner when the command executes. [ReadSourceParmGet](../../src/tools/q3converter/Q3Icarus.cpp "ReadSourceParmGet") checks the encoded result type and slots 1 through 16. USE reads a string after the wait, while WAIT reads a float. CSequencer::ParseTask retains the group on the receiver. [PreviousMotionTask](../../src/tools/q3converter/Q3Icarus.cpp "PreviousMotionTask") lets a later Academy AFFECT on the same receiver DO and immediately join an earlier single MOVE. Cross-receiver lookup fails. A model use reassignment installs a qualified handler for a future activation. The linker still rejects synchronous RUN cycles.

Run openq4-q3-bsp-test --academy-model-script with the extracted script root and logical name. With a fixture sound resolver, common/switch_once (29 placements), common/switch_once_Doorcam, common/switch_on including switch_off, taspir2/use_force_field, t3_stamp/end_crane_camera_only and t3_stamp/switch_null all link. The t3_stamp/end_crane_1 chain now joins the masher task in end_crane_3 and stops at opcode 26, byte 3170, on the unsupported shader clock setter. See [world dependencies](jkx-world-source-inventory.md#w8-authored-breakable-programs). Native fixtures cover malformed GETs, deferred rebinding, ordinary recursion rejection and mover task isolation. Production sound linkage, Q4 script execution and live save/load remain unqualified.

### W8 Campaign music controller

[World music targets](jkx-world-source-inventory.md#w8-independent-music-requests) extend mission.score-start and mission.music for both campaigns. A map with a literal intro and loop can now expose music_controller to SET_MUSIC_STATE without a dynamic profile. Profile selection preserves the script request. The literal branch skips dynamic exit selection while retaining scheduled channel stops. Existing score saves retain the cue and use the entity dictionary for its mode and mute state. Replay after a mid-fade restore awaits W9.

### W8 flight script qualification

[Native campaign import results](jkx-world-source-inventory.md#w8-flight-receivers-and-production-audio) supersede the earlier X-wing and Byss player binding gaps. Use the RBSP fixture with `--emit-script jk2` or `--emit-script jk3` and an IBI path to inspect generated receiver tasks. That probe uses placeholder cues. The separate staged converter verified the actual sounds. Live cancellation and counter ordering remain W9 checks.

### F7 Mind Trick callbacks

The native SP converter binds mindtrickscript and SET_MINDTRICKSCRIPT through the same campaign runner names, including clear and deferred self-reference. A spawned NPC receives mindtrick_function and tries that slot before normal ally and enemy reactions. Outcast bespin_undercity 72, cairn_assembly 255 and doom_detention 156 still need actor admission when those maps are converted. Verify clearing the callback in all three and restoring it in Bespin. No Academy stock placement was found.

### Academy scripted pushes and pulls

The [F3 script dispatch](jkx-force-source-inventory.md#f3-scripted-throws) extends the Rosh request path. Native ICARUS conversion recognizes the Academy push, fake push and pull setters. Q3_SetForcePower queues a request on the addressed actor. A later false cancels before Think. The fake operation ignores the argument and completes during the setter. NPC object interactions still need their own caster support. A separate scripted USE remains independent of the throw.

### G0 scripted subtitle flags

The [dialogue filter](jkx-systems-source-inventory.md#g0-campaign-dialogue-filter) preserves the actor flag, GET mask, and projected campaign skill in translated scripts. Check the override with both values of SET_USE_SUBTITLES.

See [G0 arena world settings](jkx-systems-source-inventory.md#g0-arena-world-settings) for worldspawn defaults and unchanged campaign and instance paths.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

### M0 script loading and receiver lifetime

This review supersedes the earlier missing JK3MP entries for these four decisions. The SP-only runner guard does not describe the server callback route added in `0a1c2551a` and `e24b9cc47`. Outcast MP has no corresponding retail interpreter in CODE-mp. No new save fields or network messages.

- **IBI decoding.** In Raven `85f5846` and `d71d53e8` and the OpenJK branches, CBlockMember::ReadMember skips the recorded size for RANDOM and consumes one float. The invalid cache sentinel differs across engines. [DecodeMember](../../src/tools/q3converter/Q3Icarus.cpp "icarusView_t::DecodeMember") advances by that fixed width with the usual bounds check. A translated WAIT draws on entry. Child programs inherit the caller's source title independently of the entity receiving the commands.
- **Registry.** Raven GetScript can register a program on demand. JKX links canonical literal dependencies during conversion. [LinkIcarusRun](../../src/tools/q3converter/Q3Icarus.cpp "LinkIcarusRun") checks each new arena child before following its own references. Duplicate references reuse the linked function, retain the owner and execute in order. Unsupported child commands fail with the child path and byte position before output. Campaign skip registration stays out of arena conversion. Only opted-in Academy servers compile the map file, without invoking campaign main. Client and Outcast MP loading are unchanged.
- **Association.** Raven AssociateEntity replaces the name and FreeEnt erases it. [FindAffectReceiver](../../src/game/jkx/common/script/AffectEvents.inl "FindAffectReceiver") uses the latest campaign registration in saved spawn order. A script alias wins over a behavior owner's target name. Removal retires duplicate bindings in persistent spawn arguments without changing ordinary target chains. The campaign alias follows the mission even for a mixed-title receiver. On Academy servers use callbacks already bind the receiving entity directly. The inactive retail sequencer load hook does not prove MP name lookup.
- **Lifetime.** [RunTargetScript](../../src/game/Target.cpp "RunTargetScript") gives each admitted invocation a native thread. Removal cancels the spawn ID's continuation chain and releases foreign movement waiters before slot reuse. Academy ClientSpawn also frees its sequencer after the first client frame. [SpawnToPoint](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::SpawnToPoint") now retires old callbacks on the same server player slot at that boundary. The native program and thread restart own level teardown.
- **Checks and dependencies.** At `2cf3d1bb7` the LLVM 23.1.7 Release client and game linked. All four native fixtures passed. Q3 BSP covered stale RANDOM lengths, truncated payloads, duplicate arena children and campaign-command rejection. Combat policy compiled the player and behavior alias assertions. Material and saber sweep were regression checks. At live qualification use campaign aliases with duplicate names, remove one and reload, then verify ordinary targets still work. M3 must bind target_scriptrunner and NPC behavior roots before exercising arbitrary late names, MP AFFECT or a player-owned wait across respawn. The registry remains partial outside translated closures. M2 owns interruption and waiter traces. Prior gameplay observations do not verify these changes.

### M1 typed expressions

These results supersede the earlier 256-float limit, three-slot scalar GET and absent arena-expression findings. The JK2SP and JK3SP baselines are Raven `85f5846` and `d71d53e8`. Academy MP exposes an additional game-side register bridge. Outcast MP has no corresponding ICARUS path. OpenJK retains the comparison formatting and pre-insert limit in the three applicable implementations.

- **Receiver slots.** [SetParm](../../src/game/jkx/script/Parameter.h "SetParm") now serves target changes and translated SETs. A signed nonzero value increments against the previous value. Signed zero copies literal text. Slots 1–16 store up to 63 bytes plus the terminator. The receiver supplies the parameter at execution, including USE and WAIT after a delay. This extends `01358696e` and preserves the absent-table retry from `7b95e34f3`.
- **Declaration and lifetime.** [ScriptVariable](../../src/game/jkx/common/script/VariableEvents.inl "ScriptVariable") encodes names to preserve case. Check all three types before allocating. Raven tests the current count against 32 before insertion, so entry 33 succeeds. FREE releases the name. Float defaults to zero, string to NULL and vector to three zeroes. A numeric string stays literal unless the destination is a float. SP uses the serialized world dictionary. Academy authority isolates simultaneous instances in that dictionary. The native string getter returns stored data directly, avoiding the lost output pointer in the old MP trap. No network payload or save field was added.
- **Decisions.** [FormatCondition](../../src/tools/q3converter/Q3Icarus.cpp "FormatCondition") preserves comparisons with reversed operands. EvaluateConditional formats numeric arguments with three fractional digits before Q3_Evaluate reads them. Only comparisons use this round trip. A failed GET takes the false branch even for inequality. String equality ignores case. Vectors compare all three components. Arena callbacks can test declared variables and count, while campaign-only properties remain excluded.
- **Order.** ParseLoop consumes a random draw when routing even under an untaken IF. CheckLoop draws again on entry. The generated function emits the first draw outside its task bodies. The entry count truncates and zero still executes once. Q4 supplies the stream through sys.random. JKX determines draw sites, limits and branch order. No bitwise cross-engine RNG claim.
- **Qualification.** Release game, client and four native fixtures passed. [Arena expressions](../../tools/tests/native/IcarusExpressionTest.inl) verifies generated command order, signed updates, declarations, GET, IF, ELSE and campaign-property rejection. Q3 BSP checks fractional counts, reversed ranges and comparisons. These are translation checks. Live qualification still needs both SP saves and two server instances using the same name, duplicate declarations, FREE, 33/34 declarations and cross-receiver reads.
- **Remaining boundaries.** M2 must compare route-time draws across nested RUN functions, timed recovery for negative and over-600000 ms waits, and loops nested in tasks. Check the first random result before and after the nested call and after reload. M4 owns two dynamic operands and tag/property GET coverage. Check GET failure on either side and ensure no stale value reaches ELSE. The Academy server bridge remains partial until the corresponding property consumers are available.

### M2 task ownership and recall

Raven JK2SP `85f5846` and Academy SP/MP `d71d53e8` route child streams in CSequencer::ParseRun, register task groups in ParseTask and recall commands through CTaskManager. OpenJK `260c59c2` retains this ordering. JK2MP has no equivalent interpreter. These findings extend `2cf3d1bb7` and `b215363fb` and supersede the earlier missing Academy server signal and wait findings.

- **Preparation and return.** [LinkIcarusRun](../../src/tools/q3converter/Q3Icarus.cpp "LinkIcarusRun") accounts for each RUN edge, including repeated calls to the same child. Entry consumes the preparation draws before playback. Already routed functions skip that preparation. The linked route budget is 2,048 draws. Native functions retain the return path.
- **Named tasks.** [FindLocalTask](../../src/tools/q3converter/Q3Icarus.cpp "FindLocalTask") resolves the receiver scope before DO. An empty group is already complete. Bounded loops, local subtasks and immediately joined calls use their existing execution context. Blocking commands with a later join require a known completion handle. Existing voice, animation and navigation checks stay distinct.
- **Time and recall.** [Event_IcarusWaitMS](../../src/game/script/Script_Thread.cpp "idThread::Event_IcarusWaitMS") wakes on the first update strictly after the deadline. Zero yields, negative durations can return immediately and the old seconds event remains callable. WAIT accepts signed clock operands beyond ten minutes. Motion and camera limits stay separate. RANDOM keeps its draw on recall. GET polls the parameter or scalar, including late declaration. INSERT restarts the interrupted wait on return. The interpreter retains the receiver, event and timestamp through its existing save fields.
- **Lifetime.** [Event_ScriptSignal](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_ScriptSignal") consumes a case-sensitive latch once. The Academy server partitions latches and registers by arena and clears the restarted arena. FLUSH retains the current callback and drops the receiver's suspended chain. The server admission filter excludes unrelated gameplay commands. No new network payload.
- **Remaining boundaries.** The converter needs a cross-stream task namespace and a runtime completion owner for arbitrary parallel groups. Check two delayed commands completing in reverse order, a waiting sibling in a different RUN and duplicate names. A nested FLUSH needs a nonlocal return mechanism. Require suppression of the caller continuation before admitting it. Native program restart can still terminate other arenas' threads. The multiplayer lifecycle owner must check a suspended callback in arena B while restarting A. M4 owns dynamic property GET.
- **Batch checks.** Release game and client built. All four focused fixtures passed. [Arena tasks](../../tools/tests/native/IcarusTaskTest.inl) verifies generated joins, signal order, receiver FLUSH, rejection of a child FLUSH and wait operands. Q3 BSP checks task routing and nested preparation draws. These checks cover translation. Campaign qualification still needs [restored callbacks](../../tools/tests/jkx_task_restore.py) in both SP titles, plus an Academy server run with overlapping receivers, one signal release and instance restart.

### M3 activation and retargeting

This review supersedes the missing field, campaign-only runner and arena USE findings above. Compared Raven Outcast `85f5846` and Academy `d71d53e8` with OpenJK `260c59c2` at g_target, g_trigger, NPC_spawn, Q3_Interface and g_ICARUScb. Outcast MP has relays and touches, without the ICARUS receiver. Existing JKX history includes world startup `437213928`, receiver association `2cf3d1bb7`, arena hurt callbacks `a67656fc5` and NPC initialization `dabaff27b`. Native Q4 supplies event queues, entity references, touch detection and thread execution.

- **Startup.** Academy MP links world scripts to a one-shot runner at 100 ms. Ordinary supported owners queue their own spawn event after construction. [Arena NPCs](../../src/tools/q3converter/Q3ArenaNPCMap.inl "WriteArenaNPCs") receive a linked name and sparse parameters through the spawner. Built-in BS orders stay names. NPC begin runs the callback after hull clearance, floor correction and initial behavior. Keep the two campaign spawners independent.
- **Runners and counters.** [Event_Run](../../src/game/jkx/common/script/ScriptRunner.cpp "jkxScriptRunner::Event_Run") consumes the live count before checking the callback. A positive wait on a delayed runner retains the scheduled think and activator. Immediate use only starts a cooldown. World startup never repeats. The serialized integer still occupies the original save slot. Counter pulses preserve changes made during activation and only bounce at exhaustion. Scripted Siege relays retain their mode gate.
- **Switches and timing.** Linked SET_USESCRIPT replaces the next callback without calling it. Deferred references may point back to the original handler. Direct translations retain bounded legacy selectors. [Event_SetScriptField](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_SetScriptField") interprets signed counter increments, milliseconds on runner wait fields and seconds on ordinary triggers. A new wait does not reschedule an existing delay. Both SP NPC loops consume the absolute delayed-script deadline once. Arena scripts reject the unsupported delayed timer and secondary target instead of substituting an SP operation.
- **Aliases and activation.** The original script alias survives SET_TARGETNAME. USE searches current target names, retains the sender and rechecks removal. Academy SP also handles self and the legacy walker exit. AFFECT selects a live alias within the same instance and either interrupts or flushes its return chain. SET_REMOVE_TARGET writes the NPC removal slot in all three interpreters. Only SP supplies the pain and secondary target setters.
- **Trigger policy.** [MultiTriggerRun](../../src/game/Trigger.cpp "idTrigger_Multi::MultiTriggerRun") starts the current use behavior before ambient changes and target delivery. Both MP titles retain their own button and team checks. Academy checks alliedTeam on touch, including outside Siege. Direct use applies that restriction to Siege clients. Siege also checks the round and installed class. Raven and OpenJK pass the installed name as the list operand, so an idealclass value containing a pipe does not automatically expand into a set.
- **Batch evidence.** The Release module and client built. Four native fixtures passed. [Runner checks](../../tools/tests/native/M3RunnerTest.inl) distinguish finite counts, cooldowns and repeats. [Translation checks](../../tools/tests/native/IcarusTaskTest.inl) cover INSERT, retargeting, signed counts and delayed-script units. Q3 BSP checks linked switches, sparse actor parameters, trigger and world export, Kejim's Jan callback and crystal selectors. Source review and conversion coverage do not establish live behavior.
- **Outstanding checks.** During campaign qualification save both SP titles with an interrupted runner, change count and wait, and verify one resumed activation. In two Academy arenas use identical aliases, despawn one activator before its delay and check the other arena. Verify NPC startup on retry and the first delayed call after reload. Compare direct use and touch in both MP titles. The activation event lacks Raven's distinct other pointer for runner enemy bookkeeping. The event owner must preserve that sender before testing lookup through a relay. Siege item delivery, team-balance and timed-use triggers need their respective server consumers and converter fixtures. Outcast MP ROFF target playback, general scripted NPC profiles and arbitrary dynamic callback names remain outside the linked subset.

### M4 actor properties

Compared Raven Outcast `85f5846` and Academy `d71d53e8` with OpenJK `260c59c2` at SetCommand, Q3_Set, Q3_GetFloat, Q3_GetString and their NPC consumers. This extends the typed registers in `b215363fb`, the relocation reset in `473275966` and the server callback linker in `d3685ac64`. Outcast MP has no corresponding script interpreter.

- **Dispatch and identity.** [FormatActorSet](../../src/tools/q3converter/Q3Icarus.cpp "FormatActorSet") separates server stubs from live properties. Academy MP and Outcast SP preserve fullName case, profile precedence and NULL removal independently of targetname. Academy SP has no such command. No new HUD field, save slot or network field. Two scalar GETs can compare live actor values or registers. Either failed read makes even inequality false. [ReadActorFloat](../../src/game/jkx/common/script/ActorFields.inl "ReadActorFloat") retains the signed X minimum for width and the surprising SP desired pitch read for DYAW.
- **Campaign decisions.** NPC walk and run speeds, turn rate, hearing, sight distance, vigilance and FOV feed movement and perception. The horizontal SDK cone takes twice the authored half angle. Pitch respects head limits and enemies retain yaw ownership. Team writes update native team registration separately from the preferred opponent. Free actors keep their authored affiliation with neutral SDK bookkeeping. Aggression and undying checks retain the earlier limits and damage path.
- **Health and movement.** [Player writes](../../src/game/jkx/script/PlayerDispatch.inl "idPlayer::SetScriptActorValue") cap vitals against maximum health. Campaign zero health simulates death without a normal damage callback. Academy MP keeps spectators alive and sends active clients through death. Campaign NPCs can exceed their initial health. Academy server NPCs use the client cap and spend scripted armor after friendly-fire checks. Campaign friction and gravity use existing physics keys. The arena preserves NPC gravity across global changes but reports global gravity on GET.
- **Release differences.** OpenJK `fbb6aafa` restored several Academy server setters. The original MP gait, senses, facing requests and team stubs continue without running campaign logic. The converter emits a diagnostic with the field and instruction offset. Only SET_ANGLES actually sets the arena view. MP friction remains inactive. Matched stub behavior gives no credit for later OpenJK enhancements.
- **Placement.** SET_ORIGIN retains velocity. [Copy](../../src/game/jkx/common/script/PropertyEvents.inl "idEntity::Event_CopyScriptOrigin") resolves a live target in the same instance and applies a one-unit lift, velocity clear and 160 ms hold on actors. Teleport waits for an unoccupied destination at 100 ms intervals. Relocation resets path, blade and lag history where applicable. Movement hull expansion retains Q4 clearance checks.
- **Batch checks.** Release game, client and native tests compiled. BSP, Raven text, combat policy, materials and saber sweep passed. [Actor script fixtures](../../tools/tests/native/IcarusTaskTest.inl) exercise the three interpreters, including zero health, a dynamic inequality, name eligibility, copied origin and server stub ordering. Combat policy checks cover clamping and pitch. Runtime qualification remains pending.
- **Open checks.** M5 owns the pending turn wait, moving actor view copy and resumption after a blocked teleport. Check pitch and yaw while acquiring an enemy. The collision owner must compare obstructed widening and retry against InflateOwner. The mover importer must supply a scripted pivot and speed before arena offsets work on every mover. Script expression work still needs dynamic text and mixed RANDOM operands. Damage callbacks need a lethal undying check. At campaign close verify shield absorption, hostile selection and saved overrides in both campaigns and authoritative arena isolation with two clients.

### M5 movement orders

- **Source boundary.** Outcast SP (85f5846) and Academy SP (d71d53e8) use Q3_Interface setters and G_CheckTasksCompleted. A location order waits for a matching nonempty trigger label without sending the actor there. Desired turns use the actor's facing task. JK2MP has no campaign interpreter. Academy MP's released server reports unsupported navigation, look, movement flags and aim orders and returns immediately. Its velocity setter is active. The server mappings credit this completion contract only. Later OpenJK changes including fbb6aafa are separate from release behavior.
- **Task ownership.** The actor thread handoff from 8a58755ca and M2 cancellation remain in charge. The converter emits independent waits for detached single location and facing orders. Academy insertion binds the dispatched navigation serial even for parameter goals. A null goal cancels. The NPC remembers the submitted spawn ID, records arrival while interrupted and resumes an unfinished route after a full-body pose. A ground actor without AAS may still retry its direct path. Check an interrupted INSERT across save and reload, a removed and replaced target, a blocked route and release to autonomous AI before closing resume coverage.
- **Movement and weapons.** Both campaigns apply signed command bytes to the player and ordinary grounded NPCs. Zero releases the axis. The velocity setter adds the requested component and refreshes the 500 ms impulse window. Q4 owns collision. Outcast lean changes muzzle placement and suppresses timed strafe. Academy retains strafe. Academy player gaze also checks script and NPC aliases. Forced shot spacing interrupts the normal burst schedule until a weapon change. Check flying actors and ai_useRVMasterMove separately, plus avoidance, combat point selection, launch versus trigger order and sustained cinematic fire.
- **Qualification.** LLVM 23.1.7 Release client and game linked. Five native checks passed (Q3 BSP including ICARUS tasks, Raven text, combat policy, materials and saber sweep). These cover conversion and decision fixtures only. At the Vulkan campaign gate compare a detached turn and location wait, replacement orders and blocked arrival in both campaigns. Check the Academy server warning and immediate continuation followed by a velocity write. Confirm ordinary Outcast arena movement remains independent.

### M6 combat orders

- **Authority and scope.** Outcast 85f5846 and Academy d71d53e8 SP use Q3_Interface and NPC_CheckAttackScript. JK2MP has no corresponding ICARUS path. Academy MP g_ICARUScb handles named deaths and removal, attack behaviors, NOTARGET and NO_KNOCKBACK. Its aggression, enemy selection, suppression, invincibility, undying, ignore-pain, fall protection and damaging-entity cleanup stubs warn and return. OpenJK fbb6aafa restores several mutations before 260c59c2. The register measures the release callbacks. A completed warning earns no credit for actual arena AI changes.
- **NPC orders.** The 2c9d784d8 squad gate already follows the SP flag-only setters. Check eligibility on the next decision, with Academy troop dispatch independent. Explicit assignment uses source targetname. Dead and hidden enemies remain subject to native SetEnemy. The NPC owner still needs a miss-counter producer and a fixture for lock changes during loss of sight. Keep caaf5f225 direct cinematic fire separate from primary button intent. Check queued E11 and Jedi commands for protected targets. The linked attack handler fires once per decision, independent of pellet count. Compare Boba guided alternate fire, a scripted burst, a Jedi command and a specialist weapon windup before closing callback coverage. The converter links Academy campaign and arena spawn callbacks and dynamic SET_ATTACKSCRIPT. Outcast map-specific static bindings still need a general entity import pass.
- **Damage.** Check heavy-only immunity with a normal turret direct hit, a turbo shot, an AT-ST rocket and its splash. Portable sentries and configurable vehicle fire do not inherit heavy damage. Keep the saber shield separate. The Academy shield getter falls through to saber state. Dismemberment uses the campaign latch and title-specific unrestricted threshold. The Force owner must still reconcile scripted reads and clears with twin and sword timers. The vampire state is recorded. Presentation still needs mirror-only visibility for PW_DISINT_2, checked in first person, third person and a reflection.
- **Victims.** The shared receiver resolves self, current enemy or source targetname in the current instance. Kill uses the first match, preserves campaign drops and assigns server suicide credit. Removal visits all matches without invoking death, retaining native player and world protection. Check hidden 500 ms campaign actors, 100 ms server removal, ejection and bound equipment after reload. Check cleanup once against active mines, charges, thermals, a player sentry and a Seeker alongside unaffected map pickups.
- **Evidence.** LLVM 23.1.7 Release client and game linked. All five focused fixtures passed. Q3 BSP verifies attack binding and clear, named victim command order, server warnings, campaign cleanup and arena NPC parameters. Combat policy checks independent guard decisions. Materials, Raven text and saber sweep are regression checks. These are source and fixture results. The staged Vulkan batch still owns live callback counts, victim lifetime, damage, mixed actors and arena isolation.

### M7 equipment and powers

- **Campaign equipment.** Compare Outcast 85f5846 Q3_Interface lines 3297 and 3399 with Academy d71d53e8 lines 3210, 3281 and 3323 and OpenJK 260c59c2. Both scripts cap optics at one and consumables at five. SET_WEAPON distinguishes a drop from selecting nothing. A player keeps the reserve and refills the selected weapon. An NPC replaces its loadout. The weapon owner still needs independent Imperial pistol presentation, missing actor bindings and vehicle-only slots. Check switching and reselecting after a drop with the actual inventory and HUD.
- **Hand attachments.** Both campaigns remove the last cinematic model from either hand. Keep its spawn ID separate from the display weapon. Resolve converted comlink, crystal, datapad and scepter models against the receiver's joint. The converter must report unknown dependencies. Check the Academy unlit sequence twice with a custom hilt, then verify both removal orders after load. Arbitrary models and independent blade scripting remain open. Both SP scale callbacks truncate the legacy integer field independently of rendered model scale.
- **Force and allegiance.** Compare wp_saber lines 6399–6456 and 9196–9253 respectively. Extend f7fd66c0c with actor-relative object selection. Players need 15 to cast, pay five on a miss and up to 50 for multiple targets. Scripted Academy NPCs check the reserve without spending it. Verify a door, missile and loose object together and check the puzzle result. Rank zero clears knowledge, Outcast announces the first increase and the NPC flag setter clears active confusion. Check restriction consumers during combat. Academy Q3_SetObjective and G_CheckPlayerDarkSide set both allegiances to free on light-side failure. Native team lists use neutral registration. Check hostile targeting and optional red blades again after a map change.
- **Arena dispatch.** JK2MP has no corresponding ICARUS path. Academy g_ICARUScb warns and completes unsupported weapon and Force orders in the pinned release. Keep OpenJK's later restored behavior separate. The server toggle tests matching active state, excluding partial ignition. Check player and NPC command refusal with a thrown blade. The server stores integer scale percentages. Networking and presentation still need the ten-bit scale field and a renderer consumer before a remote actor can resize. The existing wire layout is unchanged.
- **Qualification.** Incremental LLVM Release build and five native suites passed. Combat policy and BSP cover rank masks, costs, equipment, hand models and server commands. Raven text, materials and saber sweep provide regression coverage. Live checks above remain scheduled for the staged Vulkan batch.

### M8 world and animation

- **Authority.** Compare Outcast 85f5846 and Academy d71d53e8 with OpenJK 260c59c2. Both Q3_Interface implementations use actor and mover callbacks. Academy g_ICARUScb handles server-side visibility, collision, motion and animation. Preserve the warning-only paths for area portals, frame ranges, extra fill and animation holds. Outcast MP has no corresponding ICARUS interpreter. Its g_trigger.c multi_trigger starts a server ROFF independently after firing ordinary targets.
- **Collision and visibility.** Extend the 7258e5d0a and a62ea3f68 placement work. Both campaigns and Academy MP separate making a body invisible from restoring solid contents. Preserve the original mask on overlap and retry after 100 ms. Player movement keeps the scripted contents until reset. AI and brush snapshots carry visibility. The network owner still needs remote player visibility and replica contents reconciliation. Test hidden, revealed and occupied bodies across respawn and client prediction. Both campaign SCF_MORELIGHT getters return bit 4. Extra fill needs participating materials. Academy broadcast and cull radius still use NPC dormancy and render bounds, with other receiver types open.
- **Mover tags and portals.** Both g_ref implementations check for the owner and generic fallback before insertion. Resolve the first eligible marker by source order within the instance. Keep the public generic alias and give duplicate markers distinct names. Campaign SET_ADJUST_AREA_PORTALS only requests a policy. ScriptMotion opens the native portal on departure from POS1 and DoneMoving closes it on return. Check reversal, blocked travel, duplicate tags and two simultaneous arena instances. The mover owner still needs retail blocked damage, binary endpoints and independent joined rotation coverage. Use native parametric movement for positions and shortest-arc turns.
- **ROFF.** Extend 1e54f9a10 and 664c542df. Both SP releases deliver the first note in G_Roff. Academy follows OpenJK's later traversal of all notes per frame. Only bound sound and effect cues play. OpenJK Academy USE and loop extensions and media without native declarations remain with the converter and mover owners. Campaign playback holds at the last sample. Academy MP Q3_Play translates the first pass, whereas Outcast MP triggers play in world space. Both G_ROFF_NotetrackCallback paths restart without translation, with any loop argument resetting the original transform. Worldspawn holds the validated named tracks once. Check loop boundaries, late ticks, interruption and the saved next cue. Named playback requires a native mover. Trigger activators without a mover, independent client cosmetic notes and arbitrary campaign clip bindings remain open.
- **Frames and channels.** Extend d93458822 MD3 playback. G_Animate completes the range at its endpoint, even when looping. Capture the issue generation at DO and join it at WAIT. Verify replacement, paused saves and endpoint wrap. Actor channels remain independent. Q3_GetAnimBoth requires two names and selects legs on disagreement. Upper and lower helpers are internal. Academy MP uses existing AI animation snapshots and an appended 28-byte player event with life and channel timing for instance join and live playback. Existing event numbers and snapshot layout stay intact. Verify remote holds across life changes, pause, joining and cancellation. The animation owner still needs exact server task replacement and general combat timer reads.
- **Qualification.** Incremental LLVM Release build passed. Combat policy covers clip durations, pose acceptance, model frame completion, script contents, sample bounds and loop policy. BSP fixtures cover motion units, invalid note tables, multiline notes, the terminal delta, server warnings, attachment of portal policy and a non-adjacent frame join. Raven text, materials and saber sweep passed as regressions. These results do not establish live playback or network equivalence.

### M9 camera and input

- **Scope.** Compared Raven 85f5846 and d71d53e8 with OpenJK 260c59c2. The two campaign TaskManager implementations pass pan direction, roll, distance and initial lerp to the camera. Outcast MP has no equivalent ICARUS path. Academy MP g_ICARUScb uses server freeze and timescale. It warns for both player locks and does not run campaign camera controls. Preserve the existing multiplayer exclusions and wire layout.
- **View ownership.** Extend the camera translator and shared player control paths from e9d30d814 and c41990e5c. Both campaigns can enable at the current player view before moving to a tag. Preserve timed zoom across a same-frame cut. Release optics and Force use on tagged entry. Disable releases the native camera. CGCam_Roll intentionally replaces the pan, including the unusual old pitch and yaw delta. Directional pans use the sign of each axis and wrap a tied half turn. Follow uses the first sixteen subjects and available joint bindings. Track reads successor speed and radius, checks arrivals every 100 ms and responds to subject distance. Unexported Ghoul2 attachments still need the model converter to supply joints and offsets. Check eye fallback against authored bolt positions.
- **View effects.** Both releases call CGCam_UpdateSmooth in normal cg_view processing on Force Speed onset. Cinematic rendering omits it. Filter position for five seconds, returning over the last 100 ms. Shake uses the cinematic zoom endpoints and a render sample independent of gameplay randomness. The Academy cinematic ROFF notetrack handlers for fovzoom and fovaccel still require a camera track producer. M8 mover clips cannot own these. The converter and camera owners should test two endpoints and an accelerated mid-shot replacement before closing that outcome.
- **Remote views.** Extend 3b7a70fa1 and 10ec95de0. A missing target preserves the previous view. Named NPCs accept controlled input and other targets can provide a passive view. A script entering a security camera bypasses the use sound and target3. Keeping the actual camera as viewer lets camera_die release its matching owner and fire target4 before closetarget. Optional camera_on and camera_off samples and sparks/spark still need available retail media and converter bindings. Check visible sparks and cues separately from destruction outputs.
- **Locks and clocks.** Q3_SetPlayerLocked stops client zero on lock and unlock regardless of the script receiver. FL_LOCK_PLAYER_WEAPONS is independent and its getter returns the receiver mask. Both campaigns and Academy MP look up a freeze target before aliases. The saved thread owner gates execution. Waiting deadlines still age. Neutral NPC physics and facing continue. Q3_SetTimeScale uses Q4's bounded timescale, independent of the weapon wheel and Force Speed. Only Academy SP protects skip time. The saved world retains the script request and releases the session override on teardown unless superseded. No new save fields.
- **Qualification.** LLVM 23.1.7 Release and fresh diagnostics passed. BSP fixtures check the timed opener, explicit tag direction, invalid floats, roll, distance, follow tag, global locks and arena warning paths. Combat policy checks pan wrapping, corner speed, smoothing, remote release and freeze target order. Materials, Raven text and saber sweep passed. Live Vulkan checks remain pending. Compare normal and skipped shots, moving targets, a destroyed camera, zoomed handoff between actors and an interrupted pan. Freeze A during a wait, continue B, save and reload, then thaw once. Check time restoration on map exit, client clock behavior on Academy MP and unchanged Outcast MP controls.

### M10 dialogue and interface

- **Scope.** Compared Raven 85f5846 and d71d53e8 with OpenJK 260c59c2. The campaign task managers advance past SOUND. A named WAIT joins the issued voice. JK2MP has no corresponding ICARUS path. JK3MP uses its server callbacks, independently of campaign UI. History f0893268d and 8150687b9 established direct dispatch and task timing. G0 (063fd3342) already implemented subtitle admission and the NPC override. M10 preserves that work.
- **Voice and captions.** The translator binds a group to a receiver token. Both campaigns check token, deadline and native logical channel. A replacement, explicit stop or fast-forward cannot bind that wait to the next line. Legacy scripts retain duration returns until reconverted. The latest admitted emitter and shader occupy the caption slot. Releasing a tagged camera clears it without stopping the voice. Q4 owns cue timing, language lookup and user opt-in. The speaker flag and proximity filter precede display. Check overlapping voices, a silent run, skip and mid-line restore separately from the audible attenuation mix.
- **Speech.** Both campaigns write the four independent NPC flags and expose raw values through GET, including the greeting bit even though the old greeting scan is disabled. Academy's shipped server warns and continues for all four. OpenJK writes NPC flags instead. The campaign subtitle and interface setters stay outside MP.
- **Arena audio.** Academy voices precede the broadcast test. Only regular voice selects the voice channel. Attenuated and global voice take AUTO. Fast-forward skips voice. A subsequent voice releases the existing server task. Nonvoice announcers and script runners broadcast. Loop commands in all three script variants use explicit shaders and accept NULL and NONE. Native MP events replay active loops on instance entry. No extra snapshot fields. The MP sound owner still needs a transient position for general sounds. Compare a moving emitter with the stationary Raven event, then check replacement, stop and late join with matching client and server binaries.
- **Display.** Campaign status display has its own switch. Camera cuts retain the bar timer. Both games fade over one second. Academy opens to 56 and 80 virtual units, then closes from 33.6 and 48 as in the release. Outcast and subsequent OpenJK use symmetric 48 unit bars. Prefixes select center print or developer output. Text colors, scroll state and the diagnostic LCARS command use the campaign receiver. Academy MP scopes prints to an instance. Q4 numeric keys and explicit script_text aliases resolve in SP. The native converter localization owner must still bind retail STR/SP package keys and MP_SVGAME references. Check localized center and scroll text with an untranslated key, language change and a second arena instance.
- **Checks.** LLVM 23.1.7 Release and fresh translation-unit diagnostics passed. BSP fixtures cover token issuance and join, print dispatch, status visibility, greeting and loop clear across script variants. Combat policy checks token expiry, camera bars, scroll timing and MP routing. Raven text, materials and saber sweep passed. Live Vulkan checks are pending the campaign batch. Reconvert scripts before testing new commands. Check Classic and Stock, interrupted lines, camera changes, restore, instance changes and unchanged JK2MP presentation.

### M11 score and skip

- **Four starts.** Raven 85f5846 and d71d53e8 and OpenJK 260c59c2 parse the intro and optional loop in CG_StartMusic. The earlier assessment predates 02871cb16 and 2a67065db. W8 already converts both names through ExportTargetMusic and WriteLevelMusic. Campaign StartMapScore accepts literal tracks and dynamic profiles, including the empty map fallback. The generated pair honors the OpenJK correction for Outcast SP's repeated intro. Arena StartLevelMusic starts one local game-world channel across duel instances, preserves target overrides and retains the dedicated baseline for clients. There is no campaign threat controller in either MP game. In Academy MP the shipped music-state and skip-script setters log unsupported requests and continue. Converted scripts now do the same, preserving a following USE.
- **Battle.** Both G_DynamicMusicUpdate implementations check a 2048 unit box on a one-second beat. Use current allegiance, neutral hostility, equipped weapon, confusion, active weapon recovery and inactive saber gates. A hostile targeting only a companion needs weapon activity. PAS and map turrets supply protected team, target, attack debounce and actual launch timestamps. The existing JKX ranged and saber deadlines represent weaponTime. The signed shot comparison bypasses distance for past shots. Otherwise check the sphere, then chest and head past 1024 units with up to three breakable panes. The low-health and corpse tally has no active track decision. Preserve the N4 alert fallback and Academy player exclusion. Check changed allegiance, confusion, a holstered duelist and distant turret fire in both campaigns.
- **Mixer.** The two SP sound paths share the one-second gain change and overlap in the last two seconds. Death and action from nonsilent states enter at full gain. Action selection uses a saved independent draw and avoids a consecutive repeat. Music_AllowedToTransition checks the strict predecessor before the next marker with 300 ms tolerance on either side, without wrapping. Native sound channels supply fades. The score still polls simulation time every 100 ms. For sample-level comparison the sound emitter owner would need to expose the playback cursor. Check action entry, death, rewind, pause and restore against the audible stream. No save layout or network changes.
- **Skip.** Both campaigns sample the USE edge during a tagged camera. G_StartCinematicSkip accelerates even when a skip callback dispatches. Native acceleration now continues beyond the root return. A second edge, timeout or camera exit can release it. Suppress newly submitted voices and reset only a skip-owned script scale. M10 caption release stays independent of a receiver's explicit sound stop. Academy's skip-flush outcome is separate from the shared sequence-flush operation. In academy1 the AFFECT receiver must stop the voice, cancel prior receiver callbacks, continue its own wait and reach camera disable and end_level. Keep the live outcome partial until verified. Compare the normal exit with USE, held USE, repeated USE and ESC, checking unrelated owners, clock, sound, overlays and restored input.
- **Evidence.** Fresh warm LLVM 23.1.7 diagnostics and incremental Release build passed. Combat policy covers allegiance, weapon and shot gates, distance boundaries, entry repetition, marker preference, gain and overlap, USE edges and clock ownership. BSP tests check arena music and warning continuation. Material, Raven text and saber sweep suites passed. Live Vulkan checks are pending the campaign batch. No current gameplay verification is inferred from older Yavin traces.

### M12 objectives and consequences

Compared Raven Outcast 85f5846 and Academy d71d53e8 against OpenJK 260c59c2. The six registered rules have eleven applicable outcomes. JK2MP has none. Only the authoritative NPC victory path applies to JK3MP. Q4 owns event serialization, script execution and item physics. The campaign or authoritative NPC supplies each decision. No save or packet fields were added.

- **Delayed betrayal.** Both g_main.cpp G_CheckEndLevelTimers paths use a strict ten-second deadline. Keep the existing event queue and reject duplicate scheduling. G_MakeTeamVulnerable clears native and scripted undying state in slot order and caps affected allies at 5–40 health. The timed path stops scripts and uses TURNED only in Academy. The Outcast pin has the timer consumer, OpenJK adds the friendly-turn producer. The ordinary non-Jedi NPC pain threshold still belongs to NPC reactions. Check it independently of the already armed deadline with sustained friendly fire.
- **Immediate and deferred failure.** Q3_Interface.cpp Q3_SetStatusText writes a status ordinal that cg_scoreboard.cpp displays through the failure table. Preserve that surprising index, including WATCHYOURSTEP selecting EMPLACEDGUNS. No automatic fall assignment is active. The native converter exports all ten Outcast failure keys. Pending player text survives script return, ordinary death first fails pending objectives (a7e5e95ed), and Q3_SetMissionFailed overrides the reason even after death. Keep the OpenJK guilt pose gates (Outcast nonnegative, Academy positive) instead of the original Outcast bone pause and Academy nonnegative test. The Academy presentation catalog lacks inherited Jan, Lando and Warden entries. Warn for missing status text and check those slots when localization supplies them. Do not borrow the other campaign's strings.
- **Keys.** Follow g_combat.cpp G_DropKey through the carrier import (424f19e5e) and SP death drops (2346e14bc). Disintegration drops at the base with zero throw velocity and native gravity, retaining opentarget. Only untargeted goodie drops expire after 30 seconds. Ordinary corpse keys release on collection or Force removal. Verify one claim after restore and whether the model exposes an independent arm key surface.
- **Victory.** Both g_combat.cpp implementations and Academy g_combat.c offer the attacker its victory slot before default speech. Reuse receiver binding and clearing from the attack path (909887a74). Saber taunts and Galak's player gloat stay separate. A higher ranked SP commander can take the line. Consume one replaceable deadline strictly after the death scream delay. Academy MP shifts this deadline on pause and has no SP commander producer. No authored victoryscript was found in the scanned campaign BSP and IBI inputs. Exercise a controlled receiver, including save during delay, consecutive kills and arena pause.
- **Academy counters.** AI_GalakMech.cpp Pilot_Update precedes entity thinks. Count reciprocal NPC seats, excluding reservations. g_trigger.cpp Touch_Multi checks flag 32 after exit refresh (default two for multiple, zero for once). Direct use bypasses the limit. Q3_Interface.cpp PrisonerObjCheck truncates the updated float for current and takes the supplied maximum operand. FREE leaves both mirrors intact. Saved world values feed the ROM mirrors and only T2_RANCOR_OBJ5 formats both counts. Check seat changes, restore, writes and campaign switching.

**Qualification.** Fresh LLVM 23.1.7 diagnostics and incremental Release compilation passed. The five focused suites passed, including timer boundaries, quota and victory policies, status translation, rejection and callback binding. The converter fixture caught a case mismatch and passed after correction. Regenerate presentation and trigger data before live checks. Vulkan restore, carrier and callback observations remain pending the campaign batch.

### M13 mission selection and travel

- **Authority and order.** Compared Raven 85f5846 code/game/g_target.cpp and g_utils.cpp, d71d53e8 code/game and codemp/game and OpenJK 260c59c2. The SP exit starts BSET_USE before checking guilt and health. Academy intercepts disconnect before G_ChangeMap. OpenJK later added the shortcut to Outcast. Keep the release distinction, the authored spawn target (e85775ac4) and Q4 session transport. JK2 HIDEINFO suppresses the loading report flag. SET_MISSION_STATUS_SCREEN sets it regardless of operand.
- **Ranking.** The earlier review of mission.academy-force-ranks predates dfe764bfe. Q3_Interface.cpp applies the five extra levels to players and NPCs, with the player datapad branch disabled in both Academy sources. The two receivers use force_sight_level and force_see_level respectively. Rank zero revokes the grant. Outcast lacks these fields. The MP callback table does not supply these five campaign setters.
- **Selection and carryover.** Follow UI_AddWeaponSelection, UI_AddThrowWeaponSelection and their removal operations plus ingamewpnselect.menu. Repeater and flechette unlock at story 7, concussion and rocket at 13, all through 19. The first free slot wins. Deselect before replacing an explosive. JKX defers inventory changes until successful confirmation so Back and unavailable destinations leave gameplay intact. Successful selection clears equipment, applies deselections and grants the selected pools. G_WriteClientSessionData and ClientBegin retain scalar kill and saber totals alongside the Force arrays on continuing maps (64559f1c2, 4245b704f). The summary still requires a complete combat-to-report count comparison, including the saber contact producers.
- **Arena isolation.** JK2MP has no target_level_change consumer. In Academy MP the world target runs use behavior before requesting a server map, without entering the campaign player or tier path. ServerSetMap keeps native match administration, supported mode and installed map validation. Reject plus menus and nonportable paths. No persistent or packet layout changed.
- **Dependencies.** No HUB exit appeared among the 25 Outcast and 33 Academy retail exits examined. Session needs saved-world loadtransition before a hub can round-trip actors and player inventory. Reject that request explicitly. Loading UI still needs the localized Outcast CG_MissionCompletion display and a visible versus HIDEINFO comparison. The existing Artus Mine content boundary remains.
- **Evidence.** Warm LLVM 23.1.7 diagnostics, incremental Release build and the five native suites passed. Tests cover all five additional rank fields, continuation versus reset, weapon gates and slots, exit order and arena entity filtering. Staged and linked game_x64.dll SHA-256 matched at 3E13F4D729F8C8737692D4BFBAD2D9C053DAD00C0B61E7ABA921FC9D962ED0F9. Muted Vulkan, Arc B580, secondary screen 1280×720, isolated charge-light profile. jkx_campaign_selection.py checked 21 briefings per language across 15 languages and traversed pages 8/1/5/6/2/3/2/3/4/3/4 on Yavin1b using both keyboard and scripted pointer input. It rejected the missing t1_sour, granted and cleared distinct Sight ranks on Jaden and Rosh, then redirected confirmation to staged Yavin1b. The player received mask 8718 and 300 power cells, retained 42 bolts and lost the old holdables. Reset counters and objective transfer passed. This does not qualify the absent tier map.
- **Arena evidence.** The same Vulkan build with jkx_campaign_selection.py --arena rejected +ingameMissionSelect and traveled from jk3/ctf1 to jk3/ffa2. A non-spectating local human slot was in game on both sides at 10736 and 5792 ms respectively, game type 3. The compiled destination queue works. Native dispatch at the server command boundary differs from Raven EXEC_NOW and the original unrestricted path. This listen-server test does not qualify remote clients or callback execution.

### Integrated script qualification

M0, M11 and M13 share an installation constraint. The map stores callable names while script-only conversion relinks programs independently. The ordinal of a runner in an export changes when an unrelated world entity gains support. On the staged Yavin maps this moved skip definitions from 174–176 to 167–169 and from 136 and 275–277 to 120 and 259–261. The authored programs and parent entities were unchanged.

[ReadAcademyScenery](../../src/tools/q3converter/Q3Convert.cpp "ReadAcademyScenery") now consumes the installed Academy SP parent and canonical script pair once before linking. Reject duplicate identities, reused ordinals, invalid numbers and unconsumed bindings. A full export still allocates map and script names together. Cast-only imports and both multiplayer paths retain their existing dispatch. No retail skip decision, voice ordering, geometry, AAS or lighting changed.

For JK2SP, 470421070 separated usable-brush activation from optional shader frames. The two bed doors have no endframe. [ValidateBaseExaminerBindings](../../src/tools/q3converter/Q3Convert.cpp "ValidateBaseExaminerBindings") checks dynamic usable brushes while retaining the four toggle doors, two brushes and one initially hidden requirement.

The Release native text, BSP, material, combat policy and saber sweep fixtures passed. Script refresh succeeded on Kejim Post, Kejim Base, Yavin1 (14 native callbacks) and Yavin1b (32). These are conversion checks. Runtime coverage is tracked separately below.

#### Campaign skip and travel checks

Muted Vulkan at 1280×720 on the secondary display, isolated charge-light profile, staged Release game DLL SHA-256 `E4FEAD89105E1B64E495F2536B3086F96BED33EB4D1DBB7E3BBD2FC892CCC0CC` matched the linked module. Movie playback was skipped.

- `jkx_yavin_opening.py --route intro_skip --character` reached Yavin1b through the authored skip. Changing the default mid-scene kept the Rodian player and both scene-specific doubles on the selected parts and voice. Rosh appeared on arrival.
- `jkx_yavin_opening.py --mode kejim` recorded nine opening lines (118, 117, 116, 114 through 109). The normal and accelerated sound probes returned 2.142 and 0 seconds respectively.
- `jkx_kejim_travel.py` accepted one cinematic1 skip. Both puppets retired, Jan remained visible at 100 health, both objectives read 1 and Kyle moved 40.44 units. The fixture positioned him in the authored Post exit and verified a visible, living Outcast player in Base. This checks handoff only, not a playthrough of the intervening encounters.

#### Arena mission handoff

M0 and M13, same Release build as the campaign checks. `jkx_npc_replication.py --scenario mission --x 3840` ran a dedicated Academy server and two muted 720p Vulkan clients. A temporary entity overlay on Pit used the server script only. All three observed NPC slot 44 change spawn identity from 86060 to 98348 without a stale order. The server alone ran the world, delayed notice and exit callbacks once in order. Both clients received one matching center print after the variable and signal checks, then entered FFA2 through target_level_change without replaying the notice or running campaign main.

Both clients reported active seats before and after travel with explicit Play requests. Initial auto-join alone intermittently left clients spectating. The fixture exercises explicit re-entry after the eight-second spectator throttle and reasserts play intent across travel. Unassisted admission remains a session-owner check. Repeat with only ui_autoJoin enabled and require both active reports without further userinfo changes. This scenario does not establish Outcast arena script support.

### H24 configuration handoff

Academy campaign saber rewards carry their pending allowance through the selection state. Confirming the style or replacement saber resumes the authored story 7 or 13 briefing. Check mid-choice saves and cancellation separately from appearance previews. See [H24 configuration](jkx-presentation-source-inventory.md#h24-configuration) for source review and pending live checks.

## X2 getdown

The SP unlit sequence in 4a211b936 joins the three consecutive Academy weapon, saber and blade operations without collapsing unrelated instructions. The Yavin1b pregetdown runner spawned Jaden and Rosh and passed control to the getdown runner. In the staged [Classic chooser test](jkx-sourcemap-qualification.md#x2-equipment-checks), Jaden used the selected staff model on the right hand during BOTH_CIN_1. Four samples compared the live bound prop with the animated joint transformed by the actor's saber_hand_origin and saber_hand_axis. All four were visible, unlit and coincident to four reported decimals. The test starts the authored runner directly and does not qualify prior encounter progression.

## X3 Scripted Force orders

The M7 and F3 implementations (7310df4b6 and f7fd66c0c) covered the receiver
and pending orders. Compare Q3_Interface.cpp in Outcast 85f5846 and Academy
d71d53e8 with OpenJK 260c59c2. Both player and NPC events now use
[WriteForceRankSP](../../src/game/jkx/sp/script/ForceOrders.h "WriteForceRankSP")
for the named rank and related Holocron knowledge. Academy's extended ranks
remain under mission.academy-force-ranks. Both campaigns keep their own
datapad and offense limits. Unsupported receivers warn and advance the
synchronous order. Academy MP g_ICARUScb.c retains the warning-only operations.
Outcast MP has no corresponding campaign script path.

Academy WP_CheckForcedPowers tries Push then Pull once per order and clears
each after the attempt, even on rejection. Fake Push stays immediate.
[Throw eligibility and reactions](jkx-force-source-inventory.md#x3-throw-receivers)
precede displacement. The puzzle's later USE is independently required.
Check live displacement, cancellation and switch activation independently of
the dictionary and converter fixtures. Save/reload during a pending order,
immunity and loose-object contacts need distinct checks.

## X5 dialogue and voice routing

Compared 85f5846 Q3_CenterPrint, d71d53e8 CenterPrint, Q3_PlaySound and codemp ICARUS with OpenJK 260c59c2 and JKX a7959c8c8, 04f3efec8 and 88b4b9264. FormatPrint preserves ! literals, @ references and ordinary diagnostic output. Campaign scripts keep independent caption, center and scroll colors. The later HUD conversion already covers all four qualified prompts found in the Academy IBI scan. Outcast retains literal mission failure. No generic third-party package coverage is implied.

Academy server ICARUS always sends cp. CG_CheckSVStringEdRef expands embedded @@@ tokens from MP_SVGAME. Only Use_Target_Print switches a single prefix to cps. Translate a qualified map key to its native string ID before sending, preserving each recipient's language. Team locations retain independent qualified lookup. MPFormatNotice applies arena token expansion for both HUD styles. The mission fixture checks all three forms on each client before travel.

Q3_PlaySound checks voice channels before the global branch. CHAN_VOICE uses a voice channel and the other positional cues use AUTO. Snap the emitter position and route a transient native world event to its PVS, including a separate listen-server check. The recipient validates instance, cue, decl and origin. The emitter can finish independently of its owner. Keep server replacement tokens, accelerated voice suppression and global announcements separate. Check a moved speaker and exclude stale instances. Both peers need the updated game module for the new event. Existing snapshot and reliable layouts are unchanged.

## X5 script registration and ordered dispatch

X5.2 compares Raven 85f5846 code/icarus, d71d53e8 code/icarus and codemp/icarus with OpenJK 260c59c2 and JKX 2cf3d1bb7, b215363fb, abeefc81f, d3685ac64 and fe7618950. Outcast MP has no corresponding interpreter. The other three paths use native conversion and Q4 thread execution. Academy MP additionally checks ArenaUseScript and authoritative receiver ownership.

- ICARUS_RegisterScript and ParseRun share compiled inputs without sharing sequencers. Resolve archive precedence before caching the immutable program for one conversion. Preserve work and child size limits on cache hits and interrogate callbacks and ROFF dependencies per receiver. Follow OpenJK when stripping only the final filename extension. RUN reads literal member zero in all three sequencers. Repeated edges reuse the same binding and still execute and charge route draws independently. Reject cycles and missing inputs. Runtime registration of arbitrary computed BSET paths remains outside the static closure.
- CTaskManager::Go enters immediately. A timed WAIT at loop entry already yields. Keep the receiver check on resume. The Outcast welder_choose loop now qualifies and the Taspir choice can request 1200 iterations. Conditional waits still have a cooperative frame guard and arena loops must be bounded. ParseLoop draws separately during routing and execution. Preserve equal and reverse ranges and nested RUN multiplicity. Confirm draw order with the repeated child fixture.
- ParseTask registers groups before CheckDo. Later declarations in the same scope replace earlier ones. Vjun1 goto_fk3 sets gait before the outstanding goal. Delay joining until WAIT. Permit literal task RUN as in Outcast cinematic9. The full scene still needs its child ROFFs. Cross-file task names and general concurrent completion need a receiver-local task registry. Check a delayed join across replacement and cancellation.
- Q3_Evaluate reads both float GET operands separately. SET_COUNT uses live counter state and SET_PARM1–16 respects table existence. Taspir's saber-state read is campaign Academy only. The shipped comparison forms include paired scalar GET and literal location. Test failed reads and reversed operands. Tag and mixed random expressions need additional translator work.
- CTaskManager::Get passes numeric SET as six-place text. Retain signed counter adjustment and completion after unknown writes or exhausted declarations. Reject invalid names, stale authority and failed typed reads. Keep the Academy prisoner check. Raven and OpenJK arena server bridges lose the returned string in a local pointer. Retain JKX's initialized typed value instead of exposing stale shared-buffer data. Test signed updates, missing-register continuation and a map transition.
- Preserve the initial script association across callback exhaustion. Server AFFECT already uses ScriptReceiver. Clear inserted loops under the same authority. Release startup removals before slot reuse. Verify a replaced use callback on the next activation and respawn while waiting. A partial tournament restart still resets all program threads. Game_local and Script_Program must retain unrelated continuations and definitions safely. Restart arena A during B's delayed action, then check one B completion and fresh A callback lookup.

## X5 interrupt skip and resume scenes

X5.3 compares Outcast 85f5846 and Academy d71d53e8 with OpenJK and the JKX paths introduced in fe7618950, 46e2b0572, e9d30d814, 1447df947 and 312a55bf5. JK2MP has no campaign interpreter. Its native mover and sound events stay independent. The campaign and Academy server translators share scheduling where their receivers agree.

- CTaskManager::Wait uses a strict floating deadline. IcarusElapsed and IcarusWakeTime preserve equality waits even beyond the exact integer clock range. CSequencer::CheckFlush discards earlier sequences on that receiver while keeping the issuing sequence and task work. JKX now permits a delayed root FLUSH and Academy INSERT with FLUSH. Deletion and cinematic cancellation still own the full lifetime. Nested RUN, branch and task flush require a return-stack owner in the translator. Check retained child work and independent receivers.
- Academy2 intro_skip inserts null voice then FLUSH on npc_jedi4, 9 and 12. Verify silence, camera release, no resumed callback and one end_level in the converted encounter. The script change alone cannot establish that live outcome.
- Academy MP Q3_SetAnimUpper/Lower and hold setters replace the task on a channel. The server assigns a token at DO and polls at WAIT. Replacement releases aliases of the same task. Neither the release nor maintained codemp supplies completion at pose expiry. Compound task groups still need multi-channel joins. Both campaign hand setters keep previous attachments when adding a prop. Either removal consumes only the last successful binding. Check consecutive adds and removal after save with a weapon equipped.
- SP Q3_SetStartFrame on a client warns and completes. The native frame tick keeps forward, reverse, looping and endpoint semantics separate from asynchronous SET_ENDFRAME. Check a switch and its next activation. Q3_SetMoreLight applies only to NPCs. Q3_SetBroadcast and Q3_SetRenderCullRadius in Academy also accept non-actors. JKX keeps native dormancy policy and expands submitted render bounds without altering collision. Check material fill, PVS crossing and clearing a scaled model.
- Both G_Roff implementations place body sounds at the sampled position. Keep OpenJK delivery of multiple notes and the native server mover loop. Test a loop reset, actor notes and removal independently. CGCam_Roff and CG_RoffNotetrackCallback use a different camera path. The native importer accepts Academy TYPE_PATH and emits cumulative samples with reversed roll, cut and lens data. The camera saves its next cue and advances using game time. Inspect cuts, direct FOV and timed zoom on kor1/camera1, t1_sour/rofs/jadenbored_camera and vjun2/roffs/vjun2_piperoom3. Acceleration is synthetic coverage. No camera path is enabled for arena scripts.

See [qualification](jkx-sourcemap-qualification.md#x5-interrupt-skip-and-resume-scenes) for execution evidence and outstanding checks.

## X6 menu capture and conditions

OpenJK UI_DataPadMenu prioritizes Force updates. Academy activation nests first-story Force and weapon help, then restores focus to the parent. Named selection and reward requests require applicable campaign state. Conversion preserves the story and completion predicates. Script redirects retain map admission checks. See [menu ownership](jkx-presentation-source-inventory.md#x6-menu-capture-and-conditions).

## X6 campaign completion and libraries

Compare d71d53e8 and OpenJK with 65087a933, fab705f9d and 7310df4b6. In Academy SP, target_level_change_use snapshots set_mission_stats_cvars before the menu. Freeze the 23 fields read by ingamemissionselect at entry, including throws, block and location counters, secrets and Force usage. Preserve saved menu values, read live totals only for an older active menu without a snapshot and clear with the draft. A shot arriving after opening must not change the report. Counter producers remain independently scored.

Q3_SetStatusText changes the next death reason. Q3_SetMissionFailed overrides it, ends play and sets a two-second floor, even on a previously dead actor. The shared status mapping uses the inherited first eight failure ordinals. Academy's SP_INGAME table omits Jan, Lando and Warden despite their inclusion in objectives.h. Keep these cases open with the converter and localization owners. Verify each missing label and explicit failure without relying on an Outcast installation.

Academy MP Q3_SetScale passes integer percentages through ten network bits in the original player and entity paths. Zero requests normal size. The native reliable entity event transmits the masked value, replays at acknowledged visibility and resets at spawn. Animated actors scale the submitted palette, bounds and attachments against the converted profile scale. No JK2MP or SP event is sent. Non-skeletal props still need renderer support for scaled vertices with matching bounds and rigid model axes. Check a static prop and skinned actor at 75, 125 and reset, including a late join and visibility loss. Reconvert non-unit profiles for baked_model_scale.

## X6 failure and scale

**mission.failure**. Compare Q3_SetStatusText, Q3_SetMissionFailed and CG_MissionFailed in Raven 85f5846, d71d53e8 and OpenJK. The early status slots are inherited even when the Academy catalogs lack Jan, Lando and Warden. The native converter preserves all previous ordinals and maps those three to dedicated Academy strings. [SetObjective](../../src/game/jkx/sp/script/Objectives.inl "idPlayer::SetObjective") also resolves them for existing installations without an Outcast archive. A pending reason alone never opens the menu. A subsequent explicit failure replaces it and retains the two-second minimum. The result screen consumes the reason and the last invested Force index survives campaign transfer. This extends the timing work in 88b9a93e7. Check the three inherited labels, explicit replacement and the [failure actions](jkx-presentation-source-inventory.md#x6-failure-and-scale).

**mission.crystal-property**. Raven d71d53e8 codemp/cgame/cg_ents.c CG_General scales the primary model and CG_Mover scales only modelindex2. OpenJK retains this distinction. The reliable ten-bit channel from 88b9a93e7 now reaches [static models](../../src/game/Entity.cpp "idEntity::SubmitPropJK3MP") and [brush attachments](../../src/game/client/ClientModel.cpp "rvClientModel::PresentPresentation"). Native axes remain orthonormal. Copy front surfaces once per changed scale, rebuild backs and bounds through FinishSurfaces, and release the cached copy after replacing its world reference. Identity and reset recover the source model. Preserve the baked rotating-model percentage, unscaled collision, script bindings, SP no-op and JK2MP exclusion. Engine render demos still reference the source asset. Check a static prop and mover through reset, reload and late join separately from the MD5 path. X6PropTest covers percentage, secondary selection and surface accounting. See the [batch checks](jkx-sourcemap-qualification.md#x6-failure-and-scale).

## X7 Siege reflections

The Korriban model pass exercises WriteMaterialDeclaration alongside the W8 model playback mapping. The authored scepter uses an additive environment stage over an opaque lit base. The three crystal shells contain only an additive environment stage. The native converter now emits an unshadowed translucent shell with a cube input even when the ordinary image count is zero. Keep the opaque reflection case and the material time expression used by the campaign playback controller unchanged. Both SP titles retain their frame and pause ownership. This does not implement a separate selective glow buffer. Q3MaterialTest exercises lit and reflection-only models and rejection of the incompatible non-additive overlay.

## X8 scripted actor placement

X8.1 compares JK2SP and JK2MP at 85f5846 and JK3SP and JK3MP at d71d53e8 with OpenJK and the current native receivers. The campaign comparison follows bb463ecd6, 4446b0530 and 88b9a93e7. The Academy server comparison follows 40d29e49e, c0adaf10e and 909887a74. Source review and remaining checks follow. Runtime evidence is tracked separately in [qualification](jkx-sourcemap-qualification.md#x8-scripted-actor-placement).

### Campaign actors

- mission.actor-width. Q3_Interface.cpp Q3_SetWidth:2936/2839 and Q3_Set SET_WIDTH use atoi then synchronous symmetric XY replacement only for NPCs. Neither invokes InflateOwner:6141/6272. Q3Icarus.cpp FormatActorSet now truncates fractional input. jkxNPC::SetActorWidth no longer vetoes occupied expansion, retains native origin/Z/link state. ReadActorFloat limits campaign GET to NPCs, returns mins[0]. Source supported within retained native half-width 1..128 trace-model limits. TestIcarusCinematicActorDimensions now checks 16.5 -> 16 and rejection of zero after truncation. Live check occupied growth still advances following script, moves once clear, height and width persist after save.

- mission.actor-relocation. Q3_SetCopyOrigin:1242/1171 uses G_Find and Q3_SetOrigin then s.angles. ClientSpawn g_client.cpp:1572/2165 supplies kyle/player. ScriptTargetName and Event_CopyScriptOrigin resolve player including rename, copy raw player view or NPC pitch, retain 1-unit lift, zero velocity and 160ms hold. MoveOwner:1179/1105 and Q3_SetTeleportDest:1208/1135 use G_SetOrigin on success. Existing Event_SetScriptOrigin / Event_TryTeleport keep separate placement and script retry. Check camera kick during copy and blocked teleport across restore. Partial beyond supported scripted mover pivots and humanoid coordinate mapping.

- mission.retarget. Q3_SetTargetName:3836/3783, Q3_SetTarget:3873/3813, Q3_SetRemoveTarget:3930/3870, Q3_SetPainTarget:3966/3906. Event_SetScriptField now keeps explicit empty player name after NULL so NextScriptVictim / Event_CopyScriptOrigin / Event_ScriptFreeze never regenerate targetname while ActorScriptAlias remains valid. Existing ScriptTargetKey routes NPC death, pain and removal dynamically. Partial for non-script fixed bindings. Check rename then NULL, AFFECT unchanged, ordinary named COPY no longer resolves.

- mission.named-removal. Q3_RemoveEnt:7709/6733. NextScriptVictim handles self/enemy/all matches. Event_RemoveNamedTarget now calls jkxJedi::RemoveScriptSaber before hidden 500ms interval to clear thrown hilt, hum, held hilt and secondary presentation without death callbacks. Preserve JK3 vehicle ejection and ordinary 100ms delay. Source supported for converted nonplayer receivers. Native world/player protection retained. Check thrown and dual saber removal with 0/100/500ms observations, no loose weapon, repeat save during pending free.

- mission.actor-stats. Q3_SetAggression:3547/3471 retains integer 1..5. G_Damage BSET_DEATH:5203/5258 and 6505/6564. CheckScriptDeath now queues existing death_function before restoring health to 1, using native RunTargetScript delayed dispatch. jkxJedi::AdjustHealthByDamage still prevents a linked Rosh from crossing the threshold. Partial pending coverage for friendly fire exceptions and callback types beyond converted death functions. Check lethal normal, bypass, linked Rosh and post-twin damage.

- mission.damage-guards. Q3_SetForceInvincible writes both FL_GODMODE and PW_INVINCIBLE. Only Academy G_Damage:6050 independently checks PW_INVINCIBLE. ScriptDamageGuardSP used in idActor::Damage/ApplyDamage and idPlayer::Damage preserves JK2 visual after SET_INVINCIBLE false while allowing damage. Event_SetScriptActorValue, ReadActorFloat, jkx::ForceInvincibleSP/SetForceInvincibleSP share existing saved keys across script, Kothos and Sith sword writes. AI_Jedi.cpp powerup replacement and expiry feed Jedi guard, knockdown and damage. Partial for visual mirroring, check script clear during 500ms heal, sword recharge expiry and save/restore. No new save fields.

### Academy server actors

* mission.spawn — NPC_spawn.c SP_NPC_spawner 1977/1955, NPC_Spawn_Do 1378/1360, NPC_Begin 869/862. WriteArenaNPCs, jkxNPCSpawner::Spawn/Event_Use/Event_Create, jkx::NPCRemainingJK3MP, jkxNPC::SpawnJK3MP/Event_BeginJK3MP now preserve alias, sparse parms, angles, assignment of use callback at spawn, count mutation and millisecond SET_WAIT. g_ICARUScb Q3_SetWait 3102/3613, Q3_SetCount 3209/3747. Checks X8MissionMPTest.inl and Q3BspTest TestArenaInfantry; regenerate arena scene before live checks. Unsupported ArenaNPCRole profiles require real model, behavior and export bindings.

* mission.retarget — Q3_SetTargetName 3241/3779 and Q3_SetTarget 3271/3809. HasScriptBehavior handles BSET_SPAWN alone for ICARUS_ValidEnt; initial script alias remains independent of current source_targetname. ScriptTargetKey retains OpenJK-only SET_REMOVE_TARGET (3869); pin 3331 warning-only. Check AFFECT original alias after SET_TARGETNAME; activate changed name twice under SET_COUNT 2, inspect death and removal recipients separately. Fixed native links remain outside dynamic source_target lookups.

* mission.named-removal — Q3_RemoveEnt 1065/1080. NextScriptVictim resolves self/enemy/all same-instance matches; Event_RemoveNamedTarget protects clients and world. StopForRemovalJK3MP now stops AI + Begin retry immediately. Event_Create suppresses pending delayed spawns on removal. Check queued spawn, blocked actor and thinking actor: no new behavior in 100 ms before free; NPC remains visible until then.

* mission.actor-relocation — MoveOwner 1868/1886, Q3_SetTeleportDest 1898/1916, Q3_SetOrigin 1932/1950, Q3_SetCopyOrigin 1973/1991, Q3_SetAngles 2025/2043. Event_SetScriptOrigin, Event_TryTeleport and Event_CopyScriptOrigin use native physics. Copy-only +1, zero velocity, knockback 160 and SetViewAngles; SDK snapshot includes deltaViewAngles, movementTime and movementFlags. Event_Create now reads current spawner axis after SET_ANGLES. Check blocked retry and copied client angle during replay. Retain partial on unsupported mover types; idMover::Event_SetMoverZOffset requires scripted_mover/source_origin.

* mission.solidity — Q3_SetSolid 4033/5125, Q3_SetInvisible 2765/3102, g_client SpotWouldTelefrag2 505/577. TrySolid retries real hull, Event_MakeNonSolid uses visible corpse or zero, reveal alone preserves zero. Partial for remote players. idEntity::WriteBindToSnapshot writes only bind owner/orientation/joint/body, idPhysics_Player snapshots omit contents, idPlayer::ReadFromSnapshot explicitly re-shows living clients, UseScriptContents excludes remote prediction. A compatible persistent per-life state channel needs multiplayer protocol ownership and local prediction, late-join, instance transfer and respawn checks. No wire changes.

### Arena triggers

Both arena titles use the native trigger brush, activation events and per-instance clients. Compare game/g_trigger.c against 121445e0d and d3685ac64. The team gates precede shared cooldown checks. Campaign script triggers retain their separate paths.

* JK2MP ReadOutcastArenaTriggers no longer discards teamnodmg. MultiTrigger tests protected team and g_ff_objectives for a player even on direct use. A free player has neither team, so both team-only flags reject them. Check both teams, free mode and friendly objective damage independently. ROFF playback after activation remains a separate mover responsibility.
* JK3MP Touch_Multi and multi_trigger gate class and side before delivery. Only trigger_multiple imports teambalance. Count live client hulls in the instance, preserve control on a tie, and latch changed majorities before the halt and wait gates. MultiTriggerRun addresses target3 or target4 after the ambient change and before the ordinary relay. Test two opposing clients, delivery during cooldown, delayed ownership and reactivation. JKX SiegeItem::Finish drops ownership before its callback where Raven clears ownership afterward. Check callbacks that read the carrier separately.

## X8 navigation and orders

X8.2 follows 1e208c95f and bb463ecd6. Compare the campaign pins 85f5846 and d71d53e8 with OpenJK codeJK2/game and code/game. The native script receiver keeps the actor's current instance. See [qualification](jkx-sourcemap-qualification.md#x8-navigation-and-orders) for the separate runtime checks.

- mission.enemy-orders, both SP. Q3_Interface.cpp Q3_SetEnemy and NPC_combat.cpp G_SetEnemy/G_ClearEnemy use targetname, ignore missing/notarget and do not require a live opponent for assignment. Academy alone keeps a valid locked opponent on explicit clear. jkx::ScriptTargetName moved from TargetEvents.inl to sp/script/TargetName.h without changing player defaults or explicitly cleared aliases. New FindScriptTargetSP supplies ordered instance lookup to jkxNPC, jkxCeilingTurret and jkxScriptRunner Event_SetNamedEnemy and FindGazeTargetSP. idAI::SetEnemy honors SP authored targets including dead/hidden while preserving native target safety, confusion and charm restrictions. ActorCombatRead/ReadActorFloat now read the raw ignore-enemies, lock, look and alerts masks. Supported for active NPC paths. Check targetname vs script alias collisions, locked NULL with a valid target, clear after unlocking, invalid assignment followed by another script operation. Generic noncombat receiver support remains dependent on its own event binding.

- mission.movement-orders, both SP. Q3_SetWalking, Q3_SetRunning and NPC_ApplyScriptFlags keep both bits, running wins. jkxNPC::Event_SetActor, Think and ScriptGaitFlags preserve the pending walk, suspend commanded stance during charmed movement and restore when stationary. Orders.h ScriptMarchReadSP preserves Q3_GetFloat's SET enum mask quirk (129 vs 145, Academy includes lean left). Supported for shared command decisions. Verify walk + run + clear run and charm transitions. Specialist animation and formation owners still require live checks.

- mission.motion-input, both SP. Q3_SetForwardMove, Q3_SetRightMove, Q3_SetVelocity and ClientAlterSpeed. idPlayer::SetScriptActorValue and NPC share ScriptCommandByte signed wrapping. SetScriptVelocity retains additive impulse and 500 ms knockback. idAI::FlyMove invokes jkxNPC::ApplyScriptInputSP before ordinary flight physics. Locomotion.inl uses commanded flight speed, avoiding compounding partial input and preserving vertical motion. Partial for direct-control/playback and early flight branches bypassing normal movement. Check extrema, zero release, repeated partial byte at constant speed and unchanged vertical motion.

- mission.scripted-movement, both SP. Q3_SetNoFallToDeath remains NPC-specific through HeadsIntoFatalFall. Q3_SetNoKnockback applies to entities, even during jumps. FormatActorSet now emits jkxSetScriptActorValue, idEntity::Event_SetScriptActorValue writes the SP flag and legacy actor callbacks delegate. NPC_behavior.cpp NPC_BSJump sets on launch in Outcast SP only and clears on landing in both. jkxNPC::UpdateJumpOrder clears on actual final landing and keeps cancellation recovery separate. Supported for these commands. Check no-knockback toggled midflight, landing and cancellation independently.

* mission.insert-navigation. The nested Academy receiver joins the submitting actor's saved goal and serial through InsertedNavGoal and WriteIcarusBody. SetActorOwner suspends only the current receiver and follows explicit same-actor joins. The task restore fixture now saves a nested navigation wait and checks serial identity, arrival and reverse continuation order after loading.
* JK3MP differs from the campaigns. Compare d71d53e8 codemp/game/g_ICARUScb.c and NPC_stats.c. Q3_SetBState, Q3_SetTempBState and Q3_SetDefaultBState route literal orders through the server script receiver. Only the normal advance-fight request waits for the task. The original SET_NAVGOAL, SET_LEADER and SET_FOLLOWDIST warn and complete. OpenJK restores their setters. ArenaUseScript and WriteIcarusBody preserve the pinned distinction. The JK2MP trigger and ROFF implementation has no matching NPC ICARUS dispatcher.

## X8 aim equip and fire

Pins 85f5846 code/game and d71d53e8 code/game, codemp/game. Compared OpenJK codeJK2/game, code/game and codemp/game NPC_CheckAttackScript, Q3_Interface, AI_BobaFett. JK2MP lacks these actor orders. JK3MP g_ICARUScb.c:2639/3022/3116/3788 logs unsupported shoot-distance, aim, spacing, alt-fire. History 909887a74 initial combat order dispatch, 7310df4b6 equipment, 52555624e motion. Warm references on NPC.h CheckAttackScript found PerformAction, Event_ScriptedE11Shot, Event_CombatE11Shot, Jedi::ThinkNPC. Checked inl dispatch separately.

mission.aim-parameters JK2SP + JK3SP. Q3_Interface.cpp Q3_SetAim (3580/3504) ignores atoi values outside 1..5 without stopping the script. Fixed Q3Icarus.cpp SET_AIM admission, jkxNPC::Event_SetActor via jkx::ScriptAimSP for both literals and parameters. Q3_SetShootDist:2762/2665 assigns float, positive override in NPCWeaponRange already present. Q3_SetShotSpacing:3686/3610 disables burst, ChangeWeapon (including Q3_SetAltFire) restores defaults. Existing Event_SetActor cancels followups, ChangeWeaponSP resets. Fixed ReadActorFloat GET after replacement via new jkxNPC::ShotSpacingSP using jkx::ShotSpacingSP including dual pistol. Supported for active NPC weapon profiles. +/-600000 ms setter safety retained. Check invalid SET_AIM then valid order and GET shot spacing after SET_ALT_FIRE.

mission.equip-weapon JK2SP + JK3SP. Compared Q3_SetWeapon, JK3 G_SetWeapon:3212 and WPTable. ScriptWeaponOrderSP and SetScriptWeaponSP already handle campaign portable ordinals, drop and none, replacing NPC masks and granting player reserves. Academy weapon 2 was wrongly changed to bryar after EquipBlaster. Kept shared bolt and legacy attachment compatibility, corrected held muzzle and weapon_attack to blaster_pistol so jkxWeaponFire::Equipped selects the correct cost and delay. Verified yavin1b.script icarus_spawn_616:10453 SET_WEAPON 2. Updated tools/tests/jkx_yavin_companion.py ROSH_STATE before/after restore, preserving explicit Bryar test. Partial for WP_TURRET, WP_EMPLACED_GUN, WP_ATST_MAIN/SIDE, WP_TIE_FIGHTER, WP_RAPID_FIRE_CONC outside portable inventory. Native turret, walker, vehicle and WeaponShooter owners require corresponding seat/muzzle and actor animations before standalone inventory use. Check attachment availability on specialist rigs and player grants.

mission.fire-policy JK2SP + JK3SP. NPC_ExecuteBState:1890/2274 strips attack on FL_DONT_SHOOT or protected prisoners, Academy exempts rampaging creatures with a Tusken draw. jkxNPC::Think samples at normal 100 ms decision cadence. ProtectedOpponent, SparePrisonerSP and Event_Attack now cover non-enemy sides, Academy exception and null-aim scripted E11 primary windup. SCF_DONT_FIRE suppresses autonomous decisions but explicit cinematic WeaponThink still handles charges. SuppressChargeSP used on SET_DONTFIRE, UpdateWeaponPresentation, BeginWeaponCharge and Event_WeaponChargeFire. SaberDroidJK3 attack checks force_fire rather than unused fire_weapon (AI_SaberDroid.cpp:398). Direct no-animation FireWeapon remains outside callback. Check suppression during charge, queued E11 and SET_FIRE_WEAPON release. Qualification pending for specialist windups.

mission.attack-callback JK2SP + JK3SP + JK3MP. NPC.cpp:1132/1262 and NPC.c:842 require BUTTON_ATTACK, invoke before ClientThink, and strip repeat from last_ucmd. Existing CheckAttackScript + ActivateBehaviorSlot resolve SP orders and authoritative JK3MP orders/functions. Fixed JK2 GalakMech::Fight WeaponThink bypass (AI_GalakMech.cpp:1117), JK3SP Boba_FireDecide:614/627/663 replaces primary. jkxStormtrooper::SelectBobaAlternateJK3 now runs before PerformAction tests callbacks. BobaAlternateCommandJK3 suppresses alternate-only rocket, disruptor and E11, Event_CombatE11Shot skips Boba alternate followups. Other SP SCF_ALT_FIRE retains primary. Direct timed beasts, SaberDroid, Mark and sentry attacks are not button producers. JK3MP InfantryBehaviorJK3MP, OrderFireJK3MP, BobaFett.inl, NPC.inl and JediFollow.inl already call server CheckAttackScript (including the persistent search path). Verify one callback per accepted primary, none on guided Boba, pellets, animation events, or MP clients, and attackscript SET_WEAPON substitution during action.

The two script fire policies and attack callbacks retain native animation and server execution. Check the Galak Mech primary, alternate Boba input and scripted interruption separately. Mounted grants remain partial under the vehicle and emplacement owners. Verify acquisition, muzzle ownership and exit restoration before treating those slots as portable weapons. See [NPC fire](jkx-npc-source-inventory.md#x8-aim-equip-and-fire).

## X12 trajectories and triggers

Blocked_Mover, Q3_Lerp2Pos and moveAndRotateCallback use the existing Q4 parametric mover. Campaign blockers retain keys and active script owners. Academy MP protects pickups. JK2MP has no script producer here.

- `mission.mover-interpolation` Campaign and Academy arena translation use authored blockage damage once. Settle combined facing before navigation and leave rotation-only movement silent. Native binary endpoint events retain target ownership. Standalone start and end wrappers have no active script producers. Check keys, pickups, occupied brushes and simultaneous deadlines.

Source review only. See the [qualification record](jkx-sourcemap-qualification.md#x12-trajectories-and-triggers) for checks.

### Q6 generated stage ownership

The installed material exporter selects the shared chair phases only
for the campaign chair skin in the active retail source set. Both games
use the scrolling red line and the inverse of the same decoded skin
alpha. The original diffuse binding, frame count, phase order and
entity-driven clock remain local to the material. The shared writer
checks each existing phase against the new output before reusing it.

Reflection cubes belong to their title. The source member, encoding,
projection, gain, alpha gate and applicable texture scales identify the
six faces. The exporter checks the current installation overlay for
all six before reusing a cube. The view and portal owners still select
their own rendering stages. Yavin's camera cube retains a separate face
convention. The sky exporter keeps both scene declarations and their
individual source records. No runtime animation or mission logic changed.

### Q6 objective and monitor media

The Outcast objective definitions still name the red, green and blue
GUI materials for `KEJIM_POST_OBJ3` through `OBJ5`. Their image stages
now use the winning `textures/system/securitycode_*.jpg` members from
the installed title. The names, blend and mip settings stay unchanged.

The three Post monitor shaders keep the loop and the retail
`mon_mothma`, `mon_mothma_idle` and `mon_mothma_back` RoQs. A verified
copy product can supply a video stage after the converter checks its
structure, dimensions and absence of an audio track. The material
parser can reopen that exact member in the active installation before
publication. Its memory file owns the bytes through cinematic close.
The native cinematic length check still runs. Standalone exports keep
their own images and videos. Neither the mission script nor the
multiplayer camera and animation clocks change.

### Q6 material stage bindings

`mission.model-playback.sp.w8clock0` keeps the source stage and frame
order, entity frame gates and the parm11 shader clock. The converter
now resolves the image for each slot through the installed title's
winning source member and SHA-256. A changed extension comes from the
actual archive lookup. Neither a matching basename nor equal pixels
from a different member select the path. Explicit custom namespaces,
mods and standalone exports retain independent output.

The original editor image can come from the media volume while the
two generated clothing layers retain the surface name from
`da4806078`. Mounted glow, reflection cube generation, video inspection
and sky output remain separate. The rechecked SP and MP portal camera
consumers retain their previous frame and view ownership. No script
operation, gameplay variant, save layout or network field changed.

## Academy map survey

JK3SP source comparison against OpenJK `code/game/Q3_Interface.cpp`,
`code/icarus/TaskManager.cpp`, the vehicle-independent Jedi power path and
`WP_RemoveSaber` in the Academy game code. See the [review record](jkx-sourcemap-qualification.md#academy-map-survey).

* **Callback ownership.** A self-directed cinematic NPC can lack a target name.
  Give the actor a collision-checked alias, keeping the original spawner
  anonymous. Resolve string parameter reads when the script executes. A wait
  between assignment and `AFFECT`, `USE` or `REMOVE` can change the recipient.
* **Motion.** Resolve literal affected receivers after collecting the map cast.
  Keep a named ROFF track on the receiver, including breakable props. Start
  moves issued by `DO` without blocking the next operation. A matching task
  wait joins completion. The native thread and entity retain cancellation and
  note delivery. Unresolved compulsory clips still reject conversion.
* **Cinematic actions.** Sample forced Lightning and Grip even in cinematic
  behavior. Lightning can use the authored facing without a selected enemy.
  Grip requires a victim. Removing the second hilt releases its pose and style
  while preserving a staff's second blade and independent scepter ownership.
  Named replacement hilts are a separate operation.
* **Strictness.** These additions serve the normal Academy importer and the
  survey. Flood classification requires a successful native scene export.
  A geometry pass does not establish that all optional effects or script
  callbacks are playable.

For Academy `SET_SABER_ORIGIN`, `CTaskManager` resolves a position tag
on the active owner before `Q3_Set` calls `WP_SetSaberOrigin`. The converted
script uses the same lookup at execution time and moves the saber through the
existing event. A missing tag ends the order. The tagged origin fixture checks
that the request does not relocate the actor.

#### ICARUS animation dependencies

Both SP versions dispatch SET_ANIM_UPPER, SET_ANIM_LOWER and SET_ANIM_BOTH through Q3_Interface. The native converter now uses the translator's BodyClip predicate for dependency discovery. Literal RUN and behavior callbacks preserve receiver context. AFFECT selects another receiver, and DO selects the task body for that caller. Computed targets and variable clip names are outside literal discovery. No change to MP, hold timing or playback.

Outcast's reusable armed Jan declaration collects requests addressed to Jan across the effective script archives. Kejim Post names four clips, including the inherited head nod. The wider scan adds BOTH_BUTTON_HOLD. Native export produced byte-identical console and two talk animations compared with the former booth bundle. The actor now keeps jan_armed_model. Earlier booth-specific instructions are historical.

Academy now follows the map's authored script fields, literal callbacks and runs. An unaddressed target_scriptrunner use callback does not start itself. In particular, the leftover opening runner in Yavin1b would have imported the wrong bank. Student spawn scripts follow the NPC class and flags. Gameplay Rosh resolves through the non-cinematic NPC's authored target name. Cinematic jobs validate the names against animation.cfg. Native plans selected nine opening clips, 35 Yavin1b cast clips, one shared companion clip and six Academy1 clips. The Yavin opening, student and Twi'lek Jaden declarations and Rosh's cinematic clip matched the earlier output byte for byte. Academy's Howler spawn references scripts/yavin1/spawn_silent.ibi, absent in the tested archives. Discovery warns and adds no inferred clips for that reference.

Muted offscreen Vulkan runs used the staged Release client, existing Kejim Post and Yavin1b maps, and isolated loose actor declarations. Explicit requests on spawned actors reported both legsClip and torsoClip for Jan's BOTH_CONSOLE1, BOTH_TALKGESTURE1 and BOTH_TALKGESTURE4 and Rosh's BOTH_CIN_46 and BOTH_CROUCH1. These samples cover clip availability and channel selection. Full encounter timing and dynamically computed script targets remain outside this check.

The Actor exporter changed its cast-library parameter in be01319ce. Three older full-function mappings still referred to bd5972a3a. The two-pistol frame event, wall exits and facial channel branches were identical in both revisions and after the companion change. Their bindings now cover those branches only. The custom character branch retained its existing fingerprint. None of these reviews changes gameplay credit.

## XL2 script dispatch

Raven's SP sequencers and the Academy server route CheckLoop into the body immediately.
OpenJK retains this order. JK2MP has no corresponding sequencer. The guard originating
in the JKX translation path (bb463ecd6) still charged a frame before a USE followed
by WAIT, and before each bounded iteration. In 9159fc801 the common translator
keeps truncation, minimum one pass, random draw order and owner checks. A timed head
sleeps on its own. Other unbounded loops save the simulation tick locally and yield
only on re-entry in the same tick. The native script event exposes the low 24 bits
of the simulation frame as an exact float. This is a cooperative Q4 safeguard.
The Academy server admits timed loops through the same scan. Detached TASK and
AFFECT waits cannot qualify their enclosing foreground loop. Existing generated
scripts require reconversion for the new scheduling.

Release compilation, focused clangd diagnostics and native RBSP and combat policy
fixtures passed. The fixtures inspect emitted code for bounded repeats, timed heads,
late and conditional sleeps and rejection of zero-delay polling. Staged and linked
game DLL SHA-256 AD7AA46AD4C798B89ECAF1785A7C4FA050B354C3A24F8A90281BFAAB70A397B1.
Live checks remain queued for both SP titles and Academy MP. Trace a polling
condition both ways, owner removal and nested loop stress against the VM budget.
Keep loop coverage partial pending nested task scheduling.

Follow-up owners and checks for this batch

- The [motion group pass](#xl2-motion-groups) handles delayed single orders.
  Replace a move before WAIT and check that the original join completes without reissuing.
- ScriptRunner and the entity dispatcher need separate sender and activator
  identities for a readable enemy property. Check accepted and rejected uses.
- The Academy MP restart owner must preserve other tournament instances' script
  threads. Restart one instance while another waits and check one completion.

## XL2 motion groups

Raven JK2SP and JK3SP Q3_Interface.cpp and Academy MP icarus/q3_interface.cpp
complete the previous task in Q3_TaskIDSet before assigning another one. Completing
a shared ID releases both navigation and facing. OpenJK retains that channel rule.
CTaskManager::Wait observes the named group. JK2MP has no corresponding sequencer.

In 39d5f01af [MotionTaskChannel](../../src/tools/q3converter/Q3Icarus.cpp "MotionTaskChannel")
recognizes single MOVE and ROTATE groups for both campaigns and the Academy
server. Adjacent waits retain the native callback. A detached DO starts immediately
and records its definition on the receiver. Delayed WAIT polls that assignment,
including from another AFFECT on the same receiver. Completion or supersession
clears it. A pure rotation releases a combined move and turn without stopping
its translation. A separate linear order keeps its own join. The native motion
path from fe7618950 and d7e02fbd5 keeps collision, travel and portals. Saved
entity keys retain the assignment without adding wire or save fields.

Release build, fresh clangd diagnostics, combat policy and native RBSP fixtures
passed. Checks cover delayed receiver MOVE joins in both SP titles and JK3MP,
an independent rotation channel, wrong receiver rejection and elevator dwell.
Staged and linked DLL SHA-256 EB3F8CDBD3E5F57459A5F7B2B21CAA2757C2C4CABC988012E6D254AB5A36055B.
Reconvert affected scripts before live checks. Interrupt a combined move with
a turn, repeat with an independent translation and reload during travel. Check
that each join resumes once. Composite parallel groups and late-bound cross-file
names still need receiver registration and completion tracking.

## XL2 arena restart

Academy MP d71d53e codemp/icarus/instance.cpp gives each sequencer a task
manager, recalls its outstanding blocks before deletion and allocates sequence
IDs from the shared interpreter. OpenJK keeps these lifetime boundaries.
Q4 tournament instances are a native adaptation. JK2MP has no Raven ICARUS
sequencer. Both campaigns retain their map-wide lifecycle.

The earlier receiver cleanup (2cf3d1bb7) and scoped registers (abeefc81f)
could not protect other arenas from idProgram::Restart. In 461194889
[LocalMapRestart](../../src/game/Game_local.cpp "idGameLocal::LocalMapRestart")
retains the compiled program for a partial scripted Academy server restart.
[CancelArenaCallbacks](../../src/game/script/Script_Thread.cpp "idThread::CancelArenaCallbacks")
retires roots, interrupted callbacks and DO children by receiver before the
engine enters shutdown and reuses spawn IDs. Invalid owners cannot resume.
Native thread IDs and functions in surviving arenas remain valid. Arena zero
respawns worldspawn, whose existing CompileText file cache deduplicates the script.
MapPopulate restores the other arenas' registers and signals before pending events
can consume them. InitScriptForMap recreates the frame-command thread and skips
the global initializer on the retained VM. A full restart still resets the VM.
Client restart, ambient music and gravity policy remain unchanged.

Source implementation closes mission.interpreter-lifetime for JK3MP.
Fresh clangd diagnostics, Release build and native policy and RBSP fixtures passed.
Policy assertions cover both restart directions, invalid receivers, the four
variants, full restart, client and unscripted paths. Staged and linked DLL SHA-256
BD2BBB9402451F31CFA8461E79E342AD98AE98603C374925269A37B1264E5A87.
Live tournament checks remain queued. Hold a receiver in a timed wait in B,
restart A, verify one completion in B and no stale activation in A. Reverse
the arenas with a pending signal, then perform a full restart and check fresh IDs.

## XL2 task routing

The pinned Outcast and Academy campaigns and Academy MP agree with OpenJK.
ParseRun routes the child on the issuing sequencer before execution, ParseTask
registers a case-sensitive name and AddTaskGroup resets duplicates. The final
routed definition wins, including for a DO before the first RUN. AFFECT assigns
the receiver. JK2MP has no corresponding sequencer.

In 2f03930db the native linker builds on the per-edge routing draws and local
completion slots from abeefc81f and 39d5f01af.
[ResolveTaskScopes](../../src/tools/q3converter/Q3Icarus.cpp "ResolveTaskScopes")
checks which synchronous call edges share group names. Independent programs
retain their native function calls. [RouteTaskCommands](../../src/tools/q3converter/Q3Icarus.cpp "RouteTaskCommands")
expands each sharing occurrence in routing order, keeping task locals together.
BSET installs a future entry without importing its names. A dual-use file
keeps both entry paths. Inputs remain owned through emission. Expansion charges
the conversion work budget, rejects unbalanced child blocks and observes the
depth, instruction, byte and output caps. Emission errors identify original
file and instruction offsets. Unsupported graphs publish no partial script.

Fresh clangd diagnostics, Release build and native policy and RBSP fixtures
passed. New fixtures cover repeated imports, forward lookup, child dispatch
and caller join in JK2SP, JK3SP and JK3MP, plus independent task files, wrong
case, separate receivers, deferred bindings and dual-use entries. Staged and
linked client SHA-256 D02D76703EECC8E9CB8246B7D5B4FF88379C98BF4D60B030FD038FA22A1FEF4E.
Reconvert affected scripts before live checks. Verify one receiver activation
per DO and one continuation after a suspended child in each applicable variant.

Keep sequence-dispatch partial until the script translator can unwind a child
FLUSH without resuming the discarded caller. Keep named-task partial until
the receiver task manager handles nested and parallel asynchronous groups.
Exercise an interrupted group containing a child DO and two pending operations.

## XL2 flush continuations

Raven JK2SP 85f58467, JK3SP and JK3MP d71d53e8 and OpenJK 260c59c2
agree in CSequencer::Flush and CheckFlush. A reached FLUSH retains the
current sequence and drops its return chain. JK2MP has no ICARUS receiver.

In 959f4b903 the native linker follows synchronous edges up to each entry
and records the end of each imported invocation. WriteIcarusBody emits the
remaining child commands up to that boundary. A taken IF returns inside
its arm. A direct loop FLUSH retains its back edge and returns after the
loop. A deferred SET registration leaves its issuer intact. Native actor
callback cancellation, waits and save state are unchanged.

Release build, fresh clangd diagnostics and native policy and RBSP fixtures
passed. The generated script checks cover both SP callers, Academy arena
task and signal ordering after FLUSH, conditional and loop exits and deferred
registration. Staged and linked client SHA-256
9ED9E10CCEC172F0E59699EED4ECB091BB64D418F8AE5F10ADEC63E0A1BE9C0A.
Live qualification remains queued. Reconvert and interrupt a child after
a wait, then verify only the child's final target activates.

Sequence and task dispatch remain partial. The task completion owner must
retire the active group on FLUSH inside TASK, including a child RUN from
that task. Check one completion, no caller continuation and preservation
of independent pending groups before enabling this case.

## XL2 nested task calls

The earlier sequence-dispatch hold is resolved for JK2SP, JK3SP and
JK3MP. JK2MP has no ICARUS manager. Raven 85f58467 and d71d53e8 and
OpenJK 260c59c2 agree on these decisions.

- ParseRun reads the filename from the command during routing. CheckRun
  enters the associated sequence on that receiver. Normal completion
  returns once. FLUSH removes that continuation after the child's tail.
  Runtime BSET selection is a separate runner decision.
- ParseTask registers the group on the receiver before execution. CheckDo
  pushes the current group, sets one return link and pops the group on
  TASK_END. An explicit wait still suspends the current sequence. A task
  declaration in another task shares the same registry. AFFECT changes it.
- In f5e3f4c6b ResolveTaskCalls checks the directed DO calls and identifies
  required declarations before emission. Native Q4 script calls preserve
  the group stack through waits. A zero continuation result unwinds enclosing
  calls after FLUSH. Named WAIT never executes completed work again.
  JKX rejects cycles and bounds task depth to 24 and linked RUN depth to 8.
  These translator safeguards are independent of Raven's gameplay rules.

Release and fresh LLVM 23.1.7 diagnostics passed. Native policy and RBSP
fixtures passed. All three variants exercised nested DO, delayed joins,
recursive rejection and a nested declaration calling a child RUN that
flushes, waits and activates one target. These checks inspect generated
script. Staged and linked client SHA-256
CE3EE17213FE90FD1E7DA64604D5F4702BBCE9B394A714FDF08264399CE78F35.
For live qualification interrupt a suspended child and check the receiver
fires the final target once and neither caller resumes.

Named-task and task-dispatch remain partial. The receiver completion owner
must track concurrent asynchronous operations separately, including a
nested group joined after movement and voice complete in either order.
Check replacement of one operation while another is still pending.

## XL2 parallel task channels

Raven JK2SP 85f58467, JK3SP and JK3MP d71d53e8 and OpenJK 260c59c2
issue MOVE, ROTATE and SOUND in order in CTaskManager::Go. A timed WAIT
starts when reached. Only a group WAIT joins outstanding command IDs.
MarkTask charges the innermost active group. JK2MP lacks that sequencer.

In 635b1fae4 the shared native translator records group assignments on
the receiver. Another DO resets only that group's markers. A nested DO
has separate assignments even when its caller later waits for it.
Independent movement and facing complete through idMover. A combined
MOVE has a single assignment, released on replacement of either half.
Q4 keeps independent callbacks so a shorter rotation cannot strand a
translation. Successful speech keeps the exact voice token. SP tests
playback and JK3MP retains its authoritative replacement rule. Group
state uses the existing saved entity keys and script stack.

The earlier bd4d08646 elevator test required arrival before starting a
four-second timer. Raven begins the timer with the two-second descent.
The revised fixture checks that the return leg follows the timer and
the named join waits for the final movement. Release build, fresh clangd
diagnostics and native policy and RBSP fixtures passed. Nine new cases
cover adjacent and delayed group waits and nested replacement across
JK2SP, JK3SP and JK3MP. Staged and linked client SHA-256
BD738508222F06837694A764840E881DCD0BF016EECD249065D48555FDBB984B.

Keep named-task and task-dispatch partial. The translator's SET handlers
still need receiver-level tracking for animation and navigation in mixed
groups. Check replacement of one operation during a pending join. At live
qualification, reconvert and time the elevator, interrupt speech and check
a suspended group after reload. The fixtures verify generated script. Live callback checks
remain queued.

## XL2 actor task channels

The follow-up to 635b1fae4 handles mixed SET orders in 2e7f5c65a. Compare
Raven JK2 and JK3 (85f58467 and d71d53e8) with OpenJK 260c59c2,
Q3_Interface animation and navigation setters, NPC_SetAnim and task completion.
The translator issues independent orders before joining them. The receiver
records the accepted channel, so a failed assignment cannot claim another
animation and a second order can replace a clip at the same end time.

* JK2SP and JK3SP share upper and lower playback identity. Replacing one
  half leaves the other running. A direct nonzero hold replacing a shared
  BOTH task retires that alias. Wait for a matching token and active timer.
  Keep native animator playback and existing Academy lock checks.
* SP joins pending navigation by assignment serial, including a walker
  sent to the same marker twice. Keep JK2 goal and Academy tag eligibility.
* JK3MP keeps its own replacement rules, including clearing linked halves
  and no invented expiry for the hold setter. NAVGOAL has no pending task
  there. JK2MP has no corresponding ICARUS path.

Release compilation, focused clangd diagnostics, six mixed task conversion
cases and native replacement, zero hold and wrap checks passed. Staged
client and DLL hashes matched the linked outputs (DA6B842D and 889A0939).
Keep named-task and task-dispatch partial. Check grouped location and
facing setters against their individual wait paths. Live qualification still
needs reconversion, replacing one half during a join, repeating a goal,
reloading mid-order and checking Academy MP replacement after pose expiry.

## XL2 facing and location

a9360ca98 extends the individual movement waits from 1e208c95f and
the receiver task channels from 2e7f5c65a. Raven 85f58467 and d71d53e8,
OpenJK 260c59c2, Q3_Interface Q3_Set, G_CheckTasksCompleted and
NPC_UpdateAngles distinguish location contact from angle completion.

- Both campaigns start a location poll on DO when the actor is outside
  the requested location. A subsequent WAIT joins that worker even if
  the actor has already left the area. A newer unmatched request
  supersedes the earlier one. A matching location consumes no new slot.
- DYAW, DPITCH and VIEWTARGET replace the same angle slot. An accepted
  order gets a serial independent of its issuing thread. A replacement
  from the same thread releases the previous waiter. Polling still uses
  the native NPC command cadence. No additional turn on the same tick.
- Academy MP g_ICARUScb.c Q3_Set lines 4939-4961 and 5152 warn through
  the original setter stubs. Location completes. Angles still allocate
  TID_ANGLE_FACE. An exact NPC command, new angle assignment or scripted
  mover angle completion retires the wait. Preserve motion while retiring
  the previous combined MOVE assignment. Later OpenJK setter changes do
  not justify applying SP turns to server actors. JK2MP has no ICARUS path.

Release compilation and clangd diagnostics passed. The staged and linked
DLL share SHA-256 prefix 57FF46E9. Native RBSP and policy fixtures passed,
including six mixed actor translations across immediate and delayed
joins. The script text checks do not prove runtime timing. Reconvert at
campaign qualification and check transient contact, replacement during
an active turn, reload during the poll and MP mover completion. Keep
task dispatch and grouping partial pending behavior-state and ROFF joins.

## XL2 behavior and playback

233dc8f4c builds on 52555624e for actor orders, fe7618950 and 591ed9656
for motion. Compare Raven 85f58467 Q3_Interface.cpp Q3_SetBState and
Q3_Play, d71d53e8 Q3_Interface.cpp and g_ICARUScb.c, and OpenJK
260c59c2. The actor owns the accepted assignment. The converter emits
the group token after successful dispatch and joins it at WAIT.

- Both campaigns and Academy MP hold TID_BSTATE for a primary
  BS_ADVANCE_FIGHT order. A newer accepted order can replace it before
  arrival, including another advance. Temporary and default orders do
  not register a wait. NPC movement still owns completion.
- PLAY_ROFF assigns TID_MOVE_NAV. A later PLAY or translation retires the
  previous assignment. A loop does not allocate another task. Campaign
  joins monitor the original clip through its final sample and guard
  dependent actions on failure. Academy named prop tracks under literal
  AFFECT retain the receiver and use native entity state, including
  breakables without the mover status event.
- Academy MP Q3_Play assigns the slot on a successful cache lookup.
  The published game code does not include the retail engine. OpenJK
  RoffSystem.cpp leaves TaskIDComplete disabled on removal. Follow that
  observed source behavior and wait for replacement even after visible
  motion ends. Verify against an authoritative arena callback before
  claiming original engine equivalence. JK2MP uses trigger playback
  without an ICARUS task. Its behavior is unchanged.

Release compilation, focused clangd diagnostics and native policy and
RBSP fixtures passed. Nine mixed order translations and one grouped
prop fixture cover issuance, intervening commands and join conditions.
The existing hall test checks guarded post-motion activation. Staged
client and DLL SHA-256 prefixes match 8E5CD710 and 06F7848B. These
are translation checks. Live qualification still needs repeated
advance orders, prop interruption and reload, motion replacement and
server completion. Keep task grouping and dispatch partial while
receiver lookup across independent runner invocations and the lifetime
of outstanding assignments during replacement remain under review.

## XL2 runner identity

At d1d5b2c3b the immediate sender survives a relay separately from the original activator. In Outcast SP (85f58467, g_target.cpp:787) and Academy SP (d71d53e8, g_target.cpp:785), target_scriptrunner_use calls G_SetEnemy after use admission. NPC_combat.cpp:347/403 rejects null and notarget senders. Academy redirects an occupied gun to its driver. Academy MP (d71d53e8 g_target.c:824, OpenJK 260c59c2:857) assigns other directly, including null. Outcast MP has no corresponding ICARUS runner.

Named activation, native target lists and random relays forward the sender to UseFrom. Direct activation has no sender. Count, cooldown and pending checks precede assignment. The existing delayed event retains the activator for runonactivator. A spawn ID in the existing saved dictionary guards against slot reuse. The same receiver lookup supplies KILL and REMOVE enemy (OpenJK Q3_Interface.cpp:7681/7793 and 9671/9727, Academy server Q3_Kill and Q3_Remove). SP GET reads the current targetname (original Q3_Interface.cpp:8668/10560 and OpenJK). Missing text fails either comparison. Academy MP lacks this getter and likewise fails both tests. No wire or save layout change.

Incremental Release, combat policy and native RBSP fixtures passed, including translation of equality and inequality for both campaigns and Academy MP. Staged DLL SHA-256 1761DBBCF01AF00A25D8A200D2E72794D0241DF1722CC323DA29CE7F4EE49A99 matched the linked module. Live checks pending for delayed activation across save/load in jkx_task_restore.py and server sender removal. Runtime-computed behavior bindings and independent task group lifetime remain open.

## XL2 computed callbacks

At ddc4ed990 the converter and receiver extend the M3 literal binding path (834f5054e, d3685ac64) and the bounded program cache (bb463ecd6). Q3_SetBehaviorSet in Outcast SP 85f58467:4260 and Academy SP d71d53e8:4230 replaces a future callback. Academy MP d71d53e8 codemp/icarus/taskmanager.cpp:531,1484 fetches arguments before calling Q3_SetBehaviorSet (g_ICARUScb.c:4345). Q3_GetString:1666 distinguishes a missing parameter table from an allocated, empty slot. OpenJK retains this ordering. Outcast MP has no corresponding ICARUS path.

Both campaigns and Academy MP accept string GET from SET_PARM1 through SET_PARM16 or a declared string when setting USE. DELAYED remains a campaign setter. The native linker follows matching literal assignments within the reachable RUN graph, checks child limits and marks those handlers as independent entries. Only maps with computed assignments receive the catalog of successfully emitted functions. The receiver resolves the current value at SET time and keeps the chosen function in the existing saved field. Failed reads leave the previous handler alone. NULL clears it. Unlinked names warn at assignment and disarm the old handler. They cannot select arbitrary engine functions.

Partial scope remains. Raven stores raw behavior names and looks up missing programs at activation. The converter needs further source discovery for names supplied solely by initial map parameters or another independently linked graph, and data-flow filtering when an unrelated assignment reuses the same parameter. Script owners still need raw BSET getters, behavior-state names, and a distinction between NULL and non-null sentinel strings. Check those against the receiver's actual activation path before closing mission.runner-switch.

Incremental Release, combat policy and native RBSP fixtures passed. Both campaigns and Academy MP compiled parameter and variable GET, linked the assigned child once and rejected an incomplete GET. Fresh resolverator diagnostics reported no errors. Linked and staged DLL SHA-256 E06660056E949EFA6F32D7B50800389CDDC0D76A1880A5E4CAB898466DC86DF7 matched. Pending live checks include jkx_task_restore.py switching an already scheduled handler before save, and Academy server activation after a register change. No map refresh or live verification in this batch.

## XL2 map behavior sources

At 996f86956 the map linker supersedes the per-root discovery path of ddc4ed990 for scene exports. The older linker still serves standalone script audits. The runtime rule remains the one traced in [computed callbacks](#xl2-computed-callbacks). In both campaigns and Academy MP the receiver supplies sparse parameter slots and the level owns declared variables. OpenJK 260c59c2 Q3_SetParm (codeJK2/game/Q3_Interface.cpp:4108, code/game/Q3_Interface.cpp:4061, codemp/game/g_ICARUScb.c:4014) bounds each string by the actual slot size. Outcast MP has no corresponding ICARUS path.

Native conversion now gathers values and reads across independently emitted roots and their RUN dependencies. Failed output does not contribute sources. Parameter fields match without case sensitivity. Declared names match exactly. The converter reads initial BSP slots 1 through 16 and follows new assignments introduced by discovered programs. Unrelated text with no effective archive program is skipped. Existing programs must pass normal translation, including Academy server validation. The original activator and script receiver remain runtime decisions. The static catalog can overinclude a real script if an unrelated actor uses its name in the same slot.

Full and script-only exports link after world movers and pickup scripts and before motion binding. A changed dynamic catalog requires regenerating map and script together. The converter refuses a script-only replacement against incompatible worldspawn bindings. Unconverted values synthesized at runtime, raw BSET names and behavior orders remain distinct checks for the script receiver.

Release compilation, combat policy and native RBSP fixtures passed. Cases cover writer before reader, sparse mixed-case BSP fields, duplicate precedence, 63-byte payloads, later assignments, failed writes and exhausted work. Fresh resolverator diagnostics reported no errors. Linked and staged client SHA-256 B3DD95E6CD79A0C902DF3685B7158A60D8B010C257A64ED9838E62826F1239E9 matched. No map refresh or live tests in this batch. At campaign qualification compare full and script-only callback names and cue indices, verify an incompatible refresh preserves installed files, then change a parameter while a runner is delayed.

## XL2 behavior names

At 7a0bb8647 both campaigns and Academy MP retain the original USE and DELAYED names separately from executable bindings. Q3_SetBehaviorSet clears on NULL. Q3_GetString reads the stored name (Raven a09d4827 codeJK2/game/Q3_Interface.cpp 8635/8662, d71d53e8 code/game/Q3_Interface.cpp 10519/10546 and codemp/game/g_ICARUScb.c 1705/1732). OpenJK 260c59c2 retains those reads at 8668/8695, 10639/10666 and 1723/1750 respectively. A missing read fails either comparison and preserves the destination of a copy. Existing map callbacks can be copied without exposing native function lookup to script variables. Refresh the map and script together for initial names. Outcast MP has no corresponding ICARUS receiver.

G_ActivateBehavior checks NPC orders before invoking scripts. The shared lookup excludes internal BS_WAIT and limits BS_FLEE to Academy SP. Campaign actor use retains native wake and tether processing. Spawners copy names and bindings independently from the deadline. The server consumes a nonzero elapsed deadline once before behavior selection and shifts positive deadlines during a pause. Academy MP Q3_SetDelayScriptTime warns and continues without creating a deadline (OpenJK codemp/game/g_ICARUScb.c 5572 and 6358). SP retains the relative millisecond setter. Existing spawn arguments hold the state with no new wire fields.

Release build and focused combat policy and RBSP fixtures passed, including original spelling, order literals, clearing, copying, comparison and continuation past an MP delay warning. Fresh resolverator diagnostics reported no errors. Linked and staged SHA-256 matched for game DLL 8C2A6E15AD4371409E6D4D2E0FBA0DC1381E5FB6EDF0DBAF88F75A358B30024E and client 883A1866D9D75FFA58DAC5B297AE8BDDC06588F76C63F19AE7AC93A3093C96BF. Live checks remain queued. Run the extended task restore fixture, compare spawned and direct NPC use, replace a handler before expiry and pause across an Academy server deadline. Synthesis of unlinked paths, other BSET fields and independent task group lifetime remain separate checks.

## XL2 receiver group lifetime

At 123f41826 the native translator uses the same receiver assignments for single and mixed voice, SP navigation and Academy MP animation groups. SP model frame ranges use the receiver's animation serial. A later AFFECT on the same authored receiver can join work without replaying it. Group registration clears the previous assignment on entry to the translated scope, including declarations inside untaken branches. DO resets the group again. Loop iterations do not repeat registration. Neither reset stops playback or movement. A navigation waiter checks the group and actor serials after yielding and cannot clear a later order. This replaces the earlier local-only single-task findings from 39d5f01af and extends the mixed channel work in 635b1fae4 and 2e7f5c65a.

The shared decisions follow Raven 85f58467 and d71d53e8 and OpenJK 260c59c2. Compare CSequencer::ParseTask and CheckDo, CTaskManager::AddTaskGroup, MarkTask and Wait. In Raven campaign TaskManager.cpp see 249/255 for registration and 842, 876 and 1088 in both titles for ownership, reset and completion. In OpenJK campaign TaskManager.cpp see 272/277 for registration, 865/864 for innermost ownership, 899/898 for group start and 1111/1110 for WAIT. Academy MP codemp/icarus/sequencer.cpp 748 and 1885-1961 and taskmanager.cpp 253, 848, 882-920 and 1094 agree. Empty groups and repeated completed waits pass. A nested DO has its own completion count. Outcast MP has no corresponding sequencer.

Release, fresh LLVM 23.1.7 diagnostics, combat policy and native RBSP fixtures passed. Twelve generated-script cases cover repeated waits across two AFFECT threads, direct and nested issuance, speech in all three applicable variants, campaign navigation and server poses. Other checks cover first WAIT before DO, redefined gait, SP frame joins and two- and three-leg patrols. Staged and linked client SHA-256 DDC52566A99EB3EDACEDA3146D8FE5DAECA33ADF843C46FF96EDF9C7C9184C22 and DLL A5D6AF8B2B63199E4F32C4C334359CA2E892EC6D7CB4C90512FC8D4FB41BD03B matched. Live qualification remains queued. Regenerate scripts together, repeat AFFECT during navigation, save and reload mid-wait and compare replacement with natural completion.

The mission interpreter still needs runtime lookup by receiver and case-sensitive task name between independently launched programs. Check a callback declaring and starting a group followed by another that waits without redeclaring it, then repeat with redeclaration and require immediate completion. Check AFFECT routing before deferred execution and same-name receiver aliases there. SP play-and-hold threads retain their dedicated lifetime and need a separate cross-thread animation check.

## XL2 independent callbacks

Raven JK2SP (85f58467) and Academy SP and MP (d71d53e8) keep named tasks on the receiving entity across script runs. OpenJK 260c59c2 retains this ordering. In the SP Sequencers compare Run, ParseTask, Flush, CheckDo and Prime. A new task with the same spelling replaces the sequence, and flushing the current commands leaves retained task definitions available. In Academy MP see ICARUS_RunScript and the entity sequencer lifetime in gameinterface.cpp. TaskManager::Wait reports an unknown group as incomplete and Go requeues the wait. CheckDo instead returns no command to Prime or Callback, so the remaining commands cannot run. Outcast MP has no corresponding ICARUS path.

[WriteGroupLookup](../../src/tools/q3converter/Q3Icarus.cpp "WriteGroupLookup") retains the direct path for the current local definition. External and replaced definitions use the receiver's exact-case binding. [Event_CallTask](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_CallTask") checks the namespace and function signature before entering a native script frame on the same thread. Q4 saves the entity keys and interpreter stack. No additional save or network fields are required.

Release compilation, fresh clangd diagnostics and native RBSP and combat policy fixtures passed. The hidden, muted Vulkan restore fixture in Pit and Yavin1b recorded entered, returned and waiting before the save, then released and replaced after load. The staged client and DLL matched the linked files (SHA-256 prefixes 7043125D and 1B0143BE). The test injects controlled callbacks into the staged maps. Native fixtures check translated output separately. Live Academy MP dispatch, registration before a deferred AFFECT starts, and campaign animation hold timing still require separate checks.

## XL2 animation assignment order

Raven JK2SP 85f58467 and JK3SP d71d53e8 agree on the order. The same flow remains in OpenJK 260c59c2. Both TaskManager::Go implementations advance after SET. See SET_ANIM_HOLDTIME_BOTH in the two Q3_Interface.cpp files (6679 and 8384 in OpenJK). They set both timers and assign the new task ID to BOTH, UPPER and LOWER immediately. A -1 hold keeps the pose while a WAIT on the previous group can finish. Replacing just one part of a clip can leave the other part pending.

The delayed worker from 68c139fc7 could wait for an unrelated animation and then hold it. It also consumed a following hold when another callback had replaced the local definition. [WriteIcarusBody](../../src/tools/q3converter/Q3Icarus.cpp "WriteIcarusBody") now leaves the hold after both DO branches. [WriteGroupWait](../../src/tools/q3converter/Q3Icarus.cpp "WriteGroupWait") uses the same per-part receiver assignments as mixed tasks from 2e7f5c65a. [FormatAnimation](../../src/tools/q3converter/Q3Icarus.cpp "FormatAnimation") also removes the implicit standalone Outcast wait retained in 312a55bf5. Native animation playback and save layout are unchanged.

Academy MP keeps its separate rule. In codemp/game/g_ICARUScb.c at d71d53e8 the hold setter warns but Q3_Set still assigns the task slots. Replacement retires the old assignment independently of visual timers. Outcast MP has no ICARUS path. Separate Academy MP checks remain for table-known clips missing on a rig and SET_ENDFRAME assigning BOTH without changing the upper and lower slots. The arena script owner should exercise both against a pending WAIT.

Release client, dedicated server and native fixture builds passed with fresh clangd checks. Native RBSP and combat policy fixtures passed. TestIcarusBodyTaskHold checks text and numeric -1 in the two campaigns, an intervening USE, displaced dispatch and a later AFFECT join. TestIcarusLiteralLoop and TestIcarusTimedBodyHold check explicit joins and standalone continuation. At campaign qualification regenerate the affected scripts, observe a running clip held before its end, then replace it across a save and verify that no old worker freezes the replacement. The earlier Pit and Yavin1b callback runs predate this change.

## XL2 AFFECT registration

Raven JK2SP 85f58467, JK3SP and JK3MP d71d53e8 route pending AFFECT sequences on the recipient during parsing. Compare ParseAffect, AddAffect, ParseTask, ParseRun and CheckAffect in each Sequencer. OpenJK 260c59c2 preserves this order (ParseAffect in codeJK2 at 619, code at 684 and codemp at 616). A task in a later AFFECT can already be called on that actor before the later commands execute. A missing recipient does not receive a pending sequence. JK2MP has no corresponding task manager.

In a20f750ae declarations still ran inside the delayed callback. [WriteTaskRoute](../../src/tools/q3converter/Q3Icarus.cpp "WriteTaskRoute") now emits the registration pass in source order before the first command. IF and LOOP share the manager. AFFECT switches receivers through [Event_AffectReceiver](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_AffectReceiver"), which uses the existing case-insensitive, instance-local registry and authority check. Missing targets skip registration. Task names remain case-sensitive. The lookup shares the existing registry in sp/script/AffectEvents.inl with Academy MP. Its four new mappings expose the file placement conflict. Keep the receiver lookup and registry together when extracting the shared script events. Each synchronous RUN contributes declarations, including a reused child whose commands remain separate. Only a fresh public entry repeats registration. No change to native thread scheduling, save or wire layouts.

Release compilation, fresh clangd diagnostics, combat policy and native RBSP fixtures passed. TestIcarusForwardAffectTask and TestIcarusRoutedChildTask check emitted order for all three ICARUS variants. The staged executable and game DLL matched their linked outputs (SHA-256 prefixes 73FAFDDC and BF6B5964). The expanded Pit and Yavin1b task restore fixture still needs the grouped live run. Require bound before entered and ensure only the newest alias receives the original task.

**Remaining receiver lifetime check.** CheckAffect looks up the current alias again and applies the routed sequence ID on that sequencer. JKX still dispatches the generated callback by name. The script thread and AFFECT owners must guard against a missing or replaced receiver acquiring the old sequence. Test late spawn, deletion and reuse, parameter retargeting and concurrent entries across a save. Exercise Academy MP authority separately. No additional completion credit for lifetime handling.

## XL2 receiver lifetime

Raven JK2SP 85f58467, JK3SP and JK3MP d71d53e8 and OpenJK 260c59c2 agree on the second lookup. ParseAffect assigns a sequence to one actor. CheckAffect looks up the current name, including a supported GET, but the actor's sequencer must still own that sequence ID. See JK2 Sequencer.cpp at 603 and 1731, Academy at 671 and 1822, and codemp sequencer.cpp at 597 and 1733. Outcast MP has no matching sequencer.

After b4501ff90 registration selected the right actor but dispatch still accepted a late spawn or replacement. [WriteTaskRoute](../../src/tools/q3converter/Q3Icarus.cpp "WriteTaskRoute") now captures every AFFECT, including leaves and loop clears. [Event_RouteAffect](../../src/game/jkx/common/script/AffectEvents.inl "idEntity::Event_RouteAffect") records the target spawn ID or absence under the issuing actor and source offset. Child threads inherit a private copy. A retained task keeps its nested routes on its owner for subsequent invocations. [RoutedAffectReceiver](../../src/game/jkx/common/script/AffectEvents.inl "RoutedAffectReceiver") checks the current alias before FLUSH, INSERT or loop clearing can affect it. A missing sequence leaves the caller running. Native callers with no routed sequence retain direct lookup.

The JKX thread save path stores route entries in the existing dictionary slot, escaping conflicting keys and keeping live spawn arguments separate. The stock path and MP protocol are unchanged. Release compilation, native RBSP and combat policy fixtures passed. Hidden muted 720p Vulkan runs on Pit and Yavin1b used the isolated charge-light profile and staged client EE285FD1 and DLL 0E3B571C (SHA-256 prefixes matched linked outputs). Both task_restore logs showed RESTORE_GROUP bound and RESTORE_ROUTE captured before save. The restored child continued after checking loop clears and only effect_route_keep ran. Two actors sharing an alias and a missing alias populated after load were exercised. These injected scripts test the VM independently of regenerated campaign content.

Native tests cover emitted leaf routes for all three ICARUS variants and retained nested dispatch for Academy. At grouped qualification check actual slot reuse, concurrent independent invocations, a retained task resumed by a different thread, changed GET parameters, and a live Academy server. The converter still restricts parameter-based AFFECT forms and certain nested dispatch shapes. Keep these operand and dispatch checks separate from receiver lifetime.

## XL2 AFFECT operands

Raven Outcast SP (85f58467, Sequencer.cpp ParseAffect and CheckAffect), Academy SP and Academy MP (d71d53e8, codemp/icarus/sequencer.cpp 630–673 and 1757–1797) and OpenJK 260c59c2 read a literal receiver or a string GET from the caller. Sequence assignment and dispatch are separate lookups. The fourth member holds the mode for GET. Outcast MP has no corresponding sequencer.

JKX c6148ddab validates both modes through ReadAffect and emits the receiver expression through AffectTarget for routing and execution. Both campaigns accept declared strings. Both campaigns and Academy MP accept SET_PARM1 through SET_PARM16. A nested AFFECT dispatches on another sequencer, so its work cannot claim the parent task’s pending animation or mover channels. The translator checks each statement directly, removing the name tests for Jan, Kyle, movers and encounter groups. Static motion and flight associations still need a provable literal identity.

Academy MP named variables remain unresolved. The server GET bridge in g_ICARUScb.c, g_main.c and sv_game.cpp forwards an existing parameter pointer but the variable path passes a local pointer through the server call. Check a declared string after an unrelated GET against the authoritative server buffer before accepting it as a receiver. The owner is the Academy MP ICARUS binding. Missing parameter storage versus an absent alias also needs a live comparison.

Release staging, combat policy and native RBSP fixtures passed. The staged game DLL matched the linked module. Fixtures cover both modes, renamed targets, continued execution, malformed GET and nested SET diagnostics. Campaign qualification still needs edited receiver values between registration and execution and an interrupted nested INSERT in live play.

## XL2 retained polling

The registered mission.loop rule repeats an ICARUS body. Outcast 85f5846 code/icarus/Sequencer.cpp CheckLoop at 1537 and Academy d71d53e8 SP at 1624 and MP at 1539 enter the sequence first and decrement positive counts only. Each entry restores its count. OpenJK 260c59c2 retains this behavior in codeJK2 at 1561, code at 1646 and codemp at 1558. JK2MP has no equivalent. A zero count runs once, a negative integer repeats indefinitely and a negative fraction above minus one truncates to zero. A random loop still consumes both its routing draw and a fresh draw on entry.

JKX 0b691b18f supersedes the zero-delay rejection recorded under XL2 script dispatch. The strict completion comparison in CTaskManager::Wait and the native jkxWaitMS event make WAIT(0) yield. The bb463ecd6 path imposed a separate task cap and checked for positive whole milliseconds. The shared translator now walks called receiver-local DO groups after declarations are available. An uncalled declaration or another actor's AFFECT cannot qualify the caller. A latched signal or skipped conditional can return immediately, so guarded loops yield on same-tick re-entry. Lost task owners return zero to stop the calling DO. Academy server preflight checks the same block structure.

The repetition rule is implemented for both campaigns and the Academy server. Exact behavioral equivalence remains partial. JKX keeps Q4 scheduling and random numbers, rejects foreground cycles without a recognized wait and requires an unconditional timed head above 2,048 iterations. Script float counters must advance by one, limiting timed counts to 16,777,216. The converter owns any future extension for waits supplied only by runtime-resolved calls or variables. Check a dynamically bound DO and a rejected non-yielding target together before widening admission.

LLVM 23.1.7 Release staging, fresh converter and RBSP diagnostics, native RBSP and combat policy fixtures passed. Cases include zero and fractional waits, negative waits, signed literal and randomized counts, retained TASK and IF loops, nested DO, independent AFFECT, latched signals, lost owners, a 4,096-pass timed poll and counter overflow. Staged and linked game DLL SHA-256 40945948944FF4A2970E1EE1BA0DD3BB67707EF8B6219A08D9631F608462D5D5. These are translation and policy checks. Regenerate scripts before live checks of Taspir and arena polling, interruption and restoration at campaign qualification.

## XL9 behavior callbacks

For both campaigns, use, anger, pain and death callbacks resolve behavior names before looking up scripts. See [droid dispatch](jkx-npc-source-inventory.md#xl9-droid-dispatch) for the gated mouse route fixture and remaining asset checks.

## XL11 campaign actors

Both SP titles retain NPC_target on the spawned actor while SET_TARGET changes the spawner's final activation. SET_COPY_ORIGIN uses its source pivot. Check renamed receivers and alternate mover pivots separately. XL16 reads start, end, frame, loop and invisible properties through the converter and runtime GET paths. A shader clock and a script frame can differ. The native expression fixture covers both campaigns. Check interrupted playback on an animated receiver. XL19 preserves inventory grants while honoring lock, emplacement and rider restrictions. Only an unarmed player needs an immediate weapon. Dedicated mounted weapon identifiers remain open. See [batch evidence](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL script readback

XL1, XL11 and XL16 compare campaign Q3_GetFloat in both titles. ReadActorFloat
returns the original bit masks for DONTFIRE, DONTSHOOT, ALT_FIRE and
USE_CP_NEAREST. DONTSHOOT belongs to the target even without NPC state.
FormatCondition now goes through the getter for the combat point comparison.
Delay script time is a signed interval. The wait getter shares the setter’s
receiver-specific conversion between native seconds and script milliseconds.
Academy MP can read WAIT. Outcast MP has no corresponding campaign runner.
Check a cleared timer and compare a raw flag against one and its full mask.
General mixed expressions, linked death callbacks and task serials remain open.

### XL50 shader clocks

Both campaigns preserve Q3_GetFloat masks 8 and 0x10000000 for the two
shader flags. G_Animate holds the outstanding MD3 step during shader
control without overwriting the MD3 frame in parameter 8. Clearing the
flag requeues one suspended tick. EF_ANIM_ALLFAST remains independent.
This extends c7c8a55e5. The RBSP expression fixture covers both reads.
Verify endpoint activation, a seek during suspension and resumption
through a portal in both campaigns. MP does not run this campaign clock.
See [Classic presentation](jkx-presentation-source-inventory.md#xl50-classic-cursors)
for the independent briefing pointer.

### XL60 Script state

Both campaign Q3_GetFloat paths read the original follow distance,
SVF_PLAYER_USABLE mask and signed time to the player's mission status
deadline. A zero distance selects the title default at movement time.
Q3_Set takes milliseconds, including negative values. The shared converter
fixture exercises both SP branches. Academy distance from authored origin
needs a source distinct from live physics position. No task completion,
pain threshold or MP setter behavior changes.

ClientAlterSpeed applies backward reduction after forced input. A forced
forward axis replaces the route direction, so a scripted retreat pays
the penalty once. Native fixtures cover both directions and the neutral
case. Check flight and direct playback separately. See [grouped checks](jkx-presentation-source-inventory.md#xl60-classic-setup).

## XL80 target reads

Raven 85f5846 and d71d53e8 Q3_GetString read properties on the current recipient. Both SP compilers accept target, target2, targetname, pain and removal targets, camera group, capture, watch and look in text conditions. The runtime reads the current values after reassignment. Spawn references protect against slot reuse and must resolve in the same instance. A missing referenced actor fails GET. A cleared string compares unequal following OpenJK. Capture can read a named navigation goal. This extends 49cd90d3a and c7c8a55e5 without changing MP callbacks.

The native expression fixture passed. The runner still needs dynamic GET-fed setters and a live rename, removal and activation sequence in both campaigns. Script waits, pursuit and equipment grants retain their existing owners.

## XL90 Live targets

Q3_SetTarget, Q3_SetTarget2, Q3_SetTargetName, Q3_SetPainTarget and Q3_SetRemoveTarget in both SP titles now accept dynamic string GET operands alongside literals. ActivationGetter records the operation on the destination so a literal target starting with GET: survives. TargetOperandSP copies the source before mutation. Failed lookup leaves the old field intact. The original script association remains separate. NPC removal and death, spawner completion, pain, counter and ordinary target fields retain their distinct owners. JK3MP keeps its reduced callback set and JK2MP has no equivalent campaign receiver.

Camera chains exposed a fixed binding from 3b7a70fa1. Both g_misc.cpp camera_use and camera_aim query the current target name again. The native camera writer now preserves those aliases. Script reassignment invalidates cached point and next-camera links so a missing target cannot resume a stale chain. This covers the five setter decisions. Other consumer behavior, map coverage and live qualification are independent.

Native expression and camera export tests passed. Check actor renaming during activation, camera cycling after clear, and deferred NPC removal in both campaigns during live qualification.

## XL100 Receiver waits

CSequencer::CheckDo and Flush (85f5846 and d71d53e8) allow the current receiver to run a task defined in a different callback. Following 959f4b903 and b4501ff90, LinkIcarusRun marks DO as capable of ending a sequence. ResolveTaskScopes propagates zero through the RUN caller while declaration-only imports and independent roots retain their boundaries. TestIcarusInsertedRunReturn checks both tails.

CTaskManager::Wait rereads a float GET while pending. Following abeefc81f, ReadWaitGet accepts supported receiver scalars as well as registers. Event_WaitForVariable polls the native receiver each update. Sparse parameters and the strict deadline remain separate. TestIcarusReceiverWait and the native BSP suite passed. These paths cover both campaigns and Academy MP. Outcast MP has no corresponding sequencer. Concurrent action completion still requires task identity checks, and synthesized RUN paths need validated dependency discovery. Live callback interruption and changing SET_WAIT checks remain pending.

## XL110 Actor callbacks

Following 7a0bb8647, 996f86956 and ddc4ed990, the two campaign importers and Event_SpawnAttempt preserve the original behavior name alongside each executable binding. Q3_SetBehaviorSet accepts spawn, awake, anger, attack, victory, lost enemy, pain, flee, death, blocked, friendly fire, friendly death and Mind Trick. Both Q3_GetString tables omit Mind Trick. USE and DELAYED retain their receiver-specific paths.

BehaviorRead, ActivationGetter and Event_SetScriptField support copying readable names, declared strings and parameters. IF compares the authored spelling. Clearing a callback clears its name. Orders and disabled entries do not introduce IBI dependencies. TestIcarusActorBehaviorNames passed. The script registry still needs validated discovery for synthesized paths. Check spawned actor callback changes and pending tasks in live campaigns. Academy arena restrictions and Outcast MP dispatch are unchanged.

## XL120 RUN channels

In JK2SP, JK3SP and JK3MP, CheckRun and MarkTask retain asynchronous work across synchronous child runs. Following 123f41826, a20f750ae and b4501ff90, the converter now tracks pending movement and frame channels through those calls. A synchronous leaf still has its public entry and original receiver. Register, PARM, declaration, free, BSET and synchronous property writes preserve the pending group. Deferred callbacks stay independent.

Q3_Set SET_ENDFRAME records its ticket at execution before yielding. Re-entry clears the previous ticket and WAIT joins the same pending serial only. MP retains its frame stub. Native RBSP fixtures passed for grouped children, independent RUN, timed waits and reset. Check actual SP switch playback and subsequent activation in game. Other asynchronous IDs and constructed script names remain open.

## XL130 Live operands

CTaskManager::Get resolves operands on the current receiver at command execution. Both campaigns and Academy MP can now read live numeric GET and RANDOM values for scalar SET fields including velocity. Campaign forced axes and friction stay outside the arena path. Campaign origin and angles read vector variables and parameters. COPY_ORIGIN accepts a computed actor name. Failed reads leave the previous order intact. SET formats six decimals and comparison keeps three. Outcast MP has no corresponding ICARUS path.

TestIcarusLiveActorOperands passed with typed rejection checks. Verify AFFECT after a wait, knockback interruption, specialist AI bypass and mover pivots in live qualification. The selection view also preserves the scrolling focus material in Missions, Button and Help without changing their actions.

## XL140 Scripted axes

Q3_SetForwardMove and Q3_SetRightMove are stored on both SP actors. Outcast ClientAlterSpeed consumes those axes for direct commands including ground droids, mouse movement, flight and probe drift. Preserve vertical flight velocity, route direction from PM_WalkMove and the distinction between frozen thinking and ROFF playback. The ground droid Think, probe Drift and NPC ControlCommand paths feed that same Outcast decision. Native hull movement stays with idAI.

Academy d71d53e8 g_navigator.h enables USENEWNAVSYSTEM. The corresponding g_active.cpp ClientAlterSpeed call is restricted to player zero. Keep NPC values readable without redirecting the NPC or removing the route speed penalty. Academy arena setters evaluate GET or RANDOM before the unsupported-axis warning without issuing movement. Preserve Q3_SetVelocity and its knockback interval. Outcast MP has no corresponding ICARUS setter.

Native command and expression fixtures passed. Live checks remain for an Outcast forced droid, a routed Academy NPC and an arena warning with no motion.

## XL150 Receiver ownership

JK2SP 85f5846 code/game/Q3_Interface.cpp, JK3SP d71d53e8 code/game/Q3_Interface.cpp and JK3MP codemp/game/g_ICARUScb.c distinguish immediate writes from blocked placement. JK2MP has no corresponding campaign task path. Immediate model and brush writes, nonvoice commands, KILL and REMOVE advance DO. A blocked teleport claims the receiver move slot. A solidification retry uses its separate resize join. AssignMoveTask replaces the old token on MOVE, ROFF and NPC or walker navigation. Both adjacent and delayed WAIT observe the receiver. Existing VM and spawn arguments carry the state.

Native script fixtures cover placement and replacement. Check interruption, save and restore and mover pivots in game. TaskChannels still needs explicit child RUN aggregation and CAMERA completion before general task closure.

## XL160 Camera tasks

- Raven TaskManager camera dispatch completes on issue. The SP ports retain camera execution. Academy MP consumes random operands and reports the server stub without loading a camera path or writing a camera group, matching CGCam and Q3_CameraGroup. Outcast MP has no corresponding campaign task owner.
- ResolveTaskScopes and RouteTaskCommands already inline moving RUN descendants transitively before TaskChannels. Their movement joins the caller's TASK. The voice followed by a loop now joins the receiver instead of inserting a synthetic delay. See 8023ffe04 for the HOLOSTART path. Check other grouped SET commands against the campaign archive before closing general task coverage.
- TestIcarusTaskCamera, TestIcarusArenaCamera and TestIcarusVoiceLoopJoin passed in native RBSP. Verify campaign playback and arena warnings at grouped qualification.

## XL170 Grouped script assignments

- JK2SP and JK3SP TaskManager::Set delegate completion to the game. The Academy MP ICARUS bridge completes only on a true game callback result. Outcast MP has no corresponding sequencer. After 8023ffe04 and ee1b56b1f, CommandTaskChannels replaces the immediate-property list for both TaskChannels and LinkIcarusRun. A normal SET no longer erases a concurrent move. The native writer still validates its operands. DO routes zero-channel commands directly and retains the per-receiver group for asynchronous work, including nested RUN. CAMERA is immediate. TEMP_BSTATE completes directly.
- SET_ENDFRAME owns TID_ANIM_BOTH even on the Academy server that warns about unsupported playback. Its token survives until assignment replacement or receiver loss. A paired animation aliases the combined slot while independent upper and lower tasks remain separate. SET_ANIMFRAME returns without Completed or an assigned slot in both campaigns and Academy MP. Only a reached command inside a task marks that group pending. DO resets the mark. An explicit WAIT can remain pending indefinitely as in Raven. The standalone command does not block the thread. No timeout or fake playback completion is added.
- TestIcarusTaskProperties and TestIcarusRunTaskChannels cover immediate properties, invalid setters, child moves, the unassigned frame and the separate replaceable end frame on all three supported paths. TestFrameAssignmentJK3MP covers replacement and serial rollover. Native tests passed. Check scripted cancellation, receiver removal and save/reload in grouped qualification. Unsupported property semantics keep their independent outcomes.

## XL180 Live script operands

Both campaigns and Academy MP use typed origin and angle reads in comparisons and copies. ReadSpatialOperand uses the live actor pose, registers and parameters. Check alternate mover pivots, computed teleports and mixed random operands separately. Academy multiplayer follows g_ICARUScb for target and name reads, warning-only secondary and pain setters, and removal aliasing. Destroyer completion follows WP_Explode and resolves the current target after splash. Native fixed pickup and start links remain outside this script decision. Outcast MP has no corresponding ICARUS path. Native RBSP fixtures passed, including rejection of campaign-only mission status time. SET_CAMERA_GROUP is a supported server warning.

The Academy summary uses the retained grid in [XL180 Academy results](jkx-presentation-source-inventory.md#xl180-academy-results). Check retargeting through a live Destroyer and an interrupted copy after load at campaign qualification.

## XL190 Spatial operands

Both SP titles and Academy MP resolve GET and RANDOM vector components in order for spatial SET. Q3_SetTeleportDest keeps destination evaluation separate from the collision retry, including named tasks. Q3_SetOriginOffset uses the authored mover pivot and signed travel. This extends XL180 to flybys and placed models. Outcast MP has no corresponding campaign dispatch. Other property types remain partial. Native RBSP and expression fixtures passed. Check occupied destinations and subsequent task completion live.

## XL200 Callbacks

Raven 85f5846 and d71d53e8 CInterpreter::GetSet and CTaskManager::Set evaluate the field before the data. Both campaigns and Academy MP resolve supported synchronous computed SET names, including a second typed GET. Follow register and parameter copies transitively through late assignments, keeping reachable authored callback programs and terminating cycles. Source names remain case insensitive. JK2MP has no corresponding ICARUS path.

The runner switch covers linked callbacks. The broader registry and property dispatch remain partial. The converter needs a known task channel before assigning an asynchronous property, and a synthesized external script needs source before linking. Reject unsupported cases and check against compiled examples before widening either boundary. Native RBSP and script fixtures passed for literals, numeric data, typed reads, rejected types and cyclic aliases. Group live use, activation and save/load checks with the campaign run.

## XL230 Protection and targets

Outcast G_Damage strips DAMAGE_NO_PROTECTION on a nonplayer with god or undying. Academy adds an independent PW_INVINCIBLE check. Actor damage and direct application share the effective campaign title and the live power deadline. Preserve direct arena and native guards. Player chair redirection precedes protection. Death clears timed protection. jkxJedi::AdjustHealthByDamage now consumes the earlier guard once, before the independent Dark Rosh partner check. Both calls in Actor.cpp pass through the actor guard. Recheck a bypass hit during recharge and lethal damage with the partner alive. Both campaigns still need a mirror-only visibility decision for SET_VAMPIRE.

Academy MP Q3_SetRemoveTarget and target changes preserve the original ICARUS association. Event_SetScriptField updates the live fields and deletes cleared targets. Unsupported secondary target fields complete without mutating USE. Reviewed 8422f7787 and 95b0e5ce0 against NPCSpawner, JediDestroyerFinishJK3MP, SiegeTarget and ActivateNamedTargets. Native nonscript links have separate ownership. Check rename, clear and removal across an activated relay. Source credit only. Guard fixtures passed in the grouped Release build.

### XL240 campaign thresholds

Both SP titles use G_Damage threshold order at the actor damage boundary. Preserve explicit no-kill, friendly player hits and bypass decisions. Invoke the NPC death behavior before restoring one health on an eligible crossing. Academy checks for an opposing client and a linked twin here. The old Jedi damage adjustment could mask that crossing. Recheck Rage, environmental damage and an exactly zero-health twin separately. MP retains its existing ownership.

Q3_SetVampire suppresses the ordinary view, including third person, through the signed surface view selector. Mirrors and remote portals retain the actor. X-ray and ordinary views suppress it. Check the fill light and outline in each view. No new save field or snapshot bit.

### XL280 Classic saves and runner effects

The remaining campaign SET_WEAPON dependency belongs to the mounted weapon and seat owners. WP_ATST_MAIN, WP_ATST_SIDE and WP_EMPLACED_GUN lack selectable campaign weapon identities. A scripted grant must address the mounted controller rather than substitute an ordinary handheld weapon. Recheck an on-foot grant, a seated grant and release in both campaigns. The existing inventory and timing paths retain their earlier evidence.

### XL290 Classic campaign and actor bindings

Both SP Q3_AddLHandModel and Q3_AddRHandModel paths now cover the 13 Outcast and 16 Academy retail hand statements, including the bartender glass and the detached scepter. Academy supplies its own comlink. The last successful prop owns removal independently of the equipped saber. Check opposite-hand removal and save restoration on the actual rigs. Arbitrary custom GLM imports remain separate.

Across 1,356 Outcast and 1,011 Academy compiled scripts, all 71 and 60 RUN operands and 184 and 148 script destinations respectively were literal. The four computed Outcast SET names read PARM5. Both SP task paths now resolve numeric GET and RANDOM for count, wait and delay before the Q3_Set equivalent, including the mikeg 100–1000 interval. Check nested registration and live delays. Dynamic asynchronous targets and Academy arena registration remain separate.

### XL300 Classic confirmation and campaign callbacks

Academy RegisterScript now follows skip dependencies from linked actors, triggers, world programs and nested callbacks. A bounded queue deduplicates canonical destinations, appends after the producer and reuses installed IDs during refresh. Exercise Korriban 2 Tavion death and t2_dpred player spawn. Outcast cinematic22 on Bespin Platform assigns its skip after USE at byte 36. A later NULL clears playback state without erasing precache ownership. Test early and late interruptions, voice release and level handoff separately. Developer level shots still require the local capture path.

### XL310 Classic load navigation and actor state

The SP CTaskManager GET and Q3_Interface frame setters resolve a number on the affected entity. Reviewed six Doom Comm color panel assignments and four Academy switch start or end assignments. FormatActorExpression retains the GET until Event_SetScriptField dispatches the value to Event_SetBrushFrame. Failed reads leave the previous assignment alone. Native operand checks passed. Check fractional values in gameplay and a replaced WAIT. Nonclient GLM root playback in G_Animate still requires scene model export and Event_AdvanceModelFrame support. No change to MP field handling.

### XL320 Classic motion and shared decisions

Raven Q3_SetCinematicSkipScript clears both NONE and NULL in both titles. FormatCinematicSkip now agrees with dependency discovery, including the unused NONE edge. TestCampaignSkipReplacement covers clearing. Keep the Academy live FLUSH outcome open pending the receiver, stopped voice and continuing caller trace.

The installed SP literals use MORELIGHT and INVISIBLE in both games, VAMPIRE in Outcast and NO_PVS_CULL and RENDER_CULL_RADIUS in Academy. Event_SetActor and the entity fallback preserve the independent bits and broadcast range. Q4 shaders opt into the fill parameter. The runtime fixture checks set and clear separately. Portal appearance and material coverage still require live checks.

### XL330 Classic menus and combat

Academy MP debits the infantry burst before NPC_CheckAttackScript. A callback replacing the equipped weapon cancels stale execution. Validate orders and follower fire with and without a replacement.

### XL340 Creation and flight

Both campaign G_Animate paths sample a nonclient GLM root until frame plus one reaches the end. Verify freeze and task completion on an imported skeletal range before extending Event_AdvanceModelFrame beyond its rigid model path.

### XL360 Classic load and probe effects

Raven G_Animate runs for eligible nonclients in both releases. A brush retains EF_SHADER_ANIM in parm 8 and its frame in parm 9. A manual seek suspends endpoint completion, including after USE. Clearing the flag resumes the same clock. Test coolant_power in kejim_base and scriptname_lava in t1_surprise. The prop converter still needs GLM root ranges before the frame-plus-one freeze can be checked.

Both ClientCommand implementations send argv(1) as the complete music string. The shared campaign command accepts quoted pairs, resolves active world and target declarations without firing their scripts, and searches the current title's converted profiles. Repeating CS_MUSIC does not restart playback. Unsupported literal tracks warn without stopping the current cue. Check profile changes and repeated requests through both campaign controllers. Runtime lookup of arbitrary unconverted files remains outside this adapter.

### XL370 Campaign saves and arena contacts

Raven and OpenJK CGCam_Roff consume only the first indexed string, which can combine a cut with a zoom. Advance across extra entries without shifting subsequent cues. Mover notes remain independent. OpenJK Academy g_roff attaches general model body audio and suppresses extreme timescales, while the original used fixed samples. Brush audio remains positional.

Of 68 Outcast and 92 Academy SP tracks inspected, only camera tracks in kor1, t1_sour and vjun2 had notes. All 20 strings were camera operations. Shipped SP event coverage excludes arbitrary mod dependencies and MP nonmover receivers. The paired camera fixture passed. Check save and resume at a cue in gameplay.

### XL380 Host controls and body queue

The two SP CG_StartMusic consumers share the native conversion tokenizer for quoted intro and loop names. Maintained OpenJK handles a distinct loop where original Outcast repeated the intro. Match default extensions, dynamic labels and empty map fallback without firing a target's use script. Check a changed loop and restore. The MP visibility callback adds independent corpse replay without changing crystal synchronization.

Script registry and scene check. LinkIcarusRun rejects an unsupported arena child before linking its descendants. Event_FlushActor requires an active thread and receiver. FlushActorCallbacks walks joined children and stops at the current thread, independent DO task, dying child or other owner. Keep the Academy live gate for voice stop plus continuation of the current thread. A successful two-token music fixture cannot establish that gate.

### XL401 Arena settings and scripted props

Raven SET_STARTFRAME and SET_ENDFRAME can address a prop without a use callback. ScriptedBreakableFrames keeps the declared MD3 samples for external targets. Check artus_mine/drill frames 0 to 8 and vjun2/reflector1 frames 0 to 6 on all four script_targetname props. Separate gap in ExportMoverModels and MoverModelAttachment for six JO func_train ore_cart.glm attachments. Bind the 22-frame GLA before checking cart_dump2 and G_Animate sample advancement. The yavin_swamp flag 32 train bypasses that path.

### XL402 Campaign sound and arena options

Both G_Animate paths assign the requested root endpoint and wait for sampled frame plus one. ExportTrainClip and BindTrainRoot retain the moving brush as the only hull and attach an animated child. AdvanceRootFrameSP observes completion at 20 Hz. JO artus_mine t313 calls t314 and t42 on the train, cart_dump2 uses [0,11) then [11,22). Flag 32 consumes one speed draw and drives the glider loop [0,39) independently. Verify mid-task saves, subsequent use and the separate JA Vjun reflector MD3 in grouped play. No MP train change.

### XL403 Campaign options and advanced host

Named campaign AFFECT PLAY_ROFF attaches literal tracks to props and movers in either title, rolls back failed callback dependencies and checks the active campaign before dispatch. Check pipes1 through pipes3 in artus_mine. Both MP readers distinguish operand spelling, accept a single v2 sample and split control bytes per CROFFSystem. Only Academy tries the scripts fallback. Nonmover replication and remote late joins remain open. Silent voice cues retain timed cleanup in both campaigns. Academy FLUSH still requires a live receiver. Academy arena NPC fire shares ShootThink burst timing for infantry and Boba. Consume timing before script callbacks and validate the target, owner and weapon before launching. Preserve JKX weapon switching because NPC_ChangeWeapon is commented out in the original and OpenJK. Saber and bowcaster follow ChangeWeapon. Check live ET_NPC weapon cue, E-11 speed and damage before promoting the profile.

### XL404 Voice banks and mounted combat

Academy arena Q3_SetAnimUpper and Q3_SetAnimLower use separate replacement tasks. Earlier reports of absent joins predate 123f41826 and e49d10a2f. BodyClip and WriteTaskAnimation now carry string GET parameters 1 through 16 through direct, paired and named actions. A rejected clip creates no wait. Repeated joins pass native RBSP fixtures. Model-local lookup still needs comparison with Raven animTable for absent clips and live replay.

### XL406 Driver info and script assignments

Academy arena g_ICARUScb.c Q3_SetAnimUpper and Q3_SetAnimLower admit the global animTable name before BG_SetAnim can fail. The server checks all 1,543 Raven d71d53e names without case sensitivity and resolves the canonical clip against the receiver. A recognized but unavailable clip still replaces the assigned channel task without changing its hold or broadcasting a pose. Reject names present only in a local animation bank. Keep the droid fallback and paired-task release from XL404. Other variants retain their own paths. Check the named wait, replacement and late join during a held pose.

### XL407 Classic video and effect visibility

Both MP movers replicate their parametric transform on first relevance. Academy ROFF stops trajectories without replaying prior notes at join. The Academy nonmover Q3_Play receiver still needs an authoritative trajectory and snapshot. No MP or Siege PLAY_ROFF caller was found in the installed IBI inventory. Check late join and nonmover events separately.

The task restore fixture now registers a camera skip, inserts a callback on an independent script runner, requests stopSound and flushes the receiver after load. Require waiting, armed, stopped and continued with neither a stale return nor camera owner.

Yavin1b passed a live skip after save and load in the staged Vulkan runtime. With sound enabled and volume zero, task_restore_jk3.log records RESTORE_FLUSH waiting before save, then armed, skipped fixture_skip, stopped and continued. No stale receiver or camera return. Disabling the sound system entirely prevented voice registration in the first attempt. The fixture uses a controlled registered skip and independent receiver, not an authored campaign exit. Dynamic script names outside the linked program set remain open.

Pit passed the same registered skip with a live receiver. Both isolated charge-light logs (task_restore_jk2.log and task_restore_jk3.log) recorded the four ordered FLUSH markers and TASK_RESTORE_END. The fixture enables the sound system with the master and music volumes at zero. It explicitly turns off automatic skipping before requesting the registered skip.

### XL408 Host controls and arena effects

Academy MP PLAY_ROFF uses numbered world tracks on script-addressed static entities and usable props. Both peers opt in at spawn. The server samples, rebases the clock on pause, removes and restores usable obstacles and cancels on AFFECT replacement. Native static snapshots carry the pose and clients relink collision. SP keeps local clip lookup. Check first relevance and interruption live. Siege brushes only transmit health and visibility. No authored arena PLAY_ROFF caller was found. Other receiver types and remote note events remain open.

### XL410 Classic menus and arena effects

Reached_Train and CG_Mover keep secondary geometry on the parent visibility and shader clock. Propagate script hide and path arrival to bound train_model only. Preserve brush frame timing when the attached GLM advances. All seven stock GLM trains are Outcast, six mine carts and the swamp glider. XL402 already supplied their animation export. Check cart frames [0,11) and [11,22), glider [0,39), waits and mid-run restore.

Academy MP g_misc and Q3_Play permit a named misc_model_breakable to receive AFFECT and PLAY_ROFF. Use authored visual angles in script reads, writes, first frame and loop. Server Think advances playback. Native static pose encoding carries visual orientation without rotating the collision box. SET frame cases in codemp g_ICARUScb explicitly reject SP frame operations. No retail MP PLAY_ROFF caller located. Test custom receiver, replacement and late join. Brush receivers, remote cues and ET_NPC rig setup remain separate.

### XL411 Server information and frame events

Raven 14cea156 Q3_Play starts a translated server track. CROFFSystem::ProcessNote dispatches every command on its originating side. G_ROFF_NotetrackCallback handles loop and resets origin2 and angles2 for any argument. Apply restart after the complete frame so another reset or Outcast cue survives. Academy has an EV_PLAY_ROFF consumer but no game emitter in either release or OpenJK. No remote cosmetics are due from that server callback. Check loop plus reset and concurrent Outcast audio on an addressed mover. Receiver coverage remains under move.

For script interruption, AffectEvents.inl flushes the receiver chain and cancels active named tracks before starting a replacement. INSERT inherits routes and skips cancellation. No additional client sound event should originate from either operation. Check a replacement on the same tick as a loop, including a queued INSERT. Dynamic script registration outside the linked dependency graph remains open.

### XL412 Classic passwords and world effects

Academy MP Q3_Play and G_RunRoff feed named brush tracks. Siege brushes admit EV_StartNamedRoff, retain authoritative completion, stop on break and replay active seeds or final pose on visibility acknowledgement. No extra snapshot bits. Check replacement, cancellation, reset and late join using a named brush fixture. No shipped arena caller confirmed.

### XL413 Classic favorites and actor feedback

Both campaign PM_Footsteps paths retain an active blade during ordinary throws. Academy selects reverse single, dual and staff walks and RUNBACK2. Preserve the signed library rate for explicit clips and exclude reverse-authored playback from foot-slide scaling in PM_SetAnimFinal order. Check scripted backing and a moving throw. Boot-depth and low-stance contact measurements remain open.

JK3MP Q3_Play holds one task across G_ROFF_NotetrackCallback restarts. A delayed replica that starts a new loop at local receipt time can otherwise stay out of phase. SiegeBrush sends the authoritative trajectory seed on a full interval restart even with the same token. Keep initial, replacement and terminal events, suppress per-tick zero-frame updates. Test delayed loop reset and PVS entry without duplicate completion.

### XL414 Find Player and scripted movers

Academy MP NPC_BSST_Default and NPC_BSGrenadier_Default consume forced fire before autonomous shots. Keep shot deadlines on protected targets, use facing for a forced shot and invoke ATTACK for alternate fire as well. Recheck enemy, weapon and life after callbacks. The original d71d53e8 script setters only warn. Do not silently adopt OpenJK setter extensions. Check guided rockets, target loss and remote effects.

Academy MP Q3_Play and CROFFSystem::SetLerp advance named clips. In G_MoverTeam order, native parametric movers queue the absolute pose before RunPhysics pushes occupants. Trains, binary doors, buttons, platforms and periodic movers can take script ownership and yield to replacement or ordinary motion. Apply the last delta once. Preserve direct SP poses and the wire layout. Check occupied and obstructed movers, replacement, pause, loops and late PVS entry. NPC trajectories are separate from mover transforms.

Outcast CG_General projects env/light_cone from tag_flash. Use six authored stages, two scrolling passes and independent lens and far radii. Refresh Artus Mine media for the new binding. Outcast mp/laser and Academy mp/crystalbeamred use authored curves, including the 400 ms wave. Review found 26 cylinder stages in 13 Outcast files and 45 in 23 Academy files. Registration alone does not play disruptor/rings. Check a rotating spotlight, the Death Star laser and Korriban beams. Academy ship exhaust still needs attached lifetime review.

### XL416 Classic host and simulation

CTaskManager::Set and Q3_SetBehaviorSet allow computed destinations. LinkIcarusRun collects typed register edges and NextBehaviorProgram resolves late writers without following cycles forever. Both SP titles dispatch campaign slots. Use and delay bindings also reach Academy MP. Exercise late parameter assignment, typed copies and nonbehavior exclusions. Computed asynchronous ownership and external callbacks remain open.

### XL417 Classic play and solo

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL419 Classic demos and actor dispatch

Both campaigns and Academy MP resolve computed SET field and value once. CommandTaskChannels and WriteComputedAssignment reserve only the reached worker. ENDFRAME owns both animation channels, ANIMFRAME leaves WAIT pending, blocked SOLID retries placement and advance-fight joins by serial. NONE and NULL clear loops. Shader toggles are SP only. Computed navigation, teleport, channel holds and nonempty sound assets need typed worker and dependency bindings. Outcast MP has no corresponding script VM.

### XL420 Multiplayer modes and event dispatch

Both campaigns and Academy MP share typed computed SET selection. Navigation, facing, upper, lower and body clips and holds dispatch through the existing receiver and join the assigned task. TELEPORT_DEST uses a script-local vector. SP LOCATION resolves a nonempty label once before polling. Academy arena location remains a warning. Outcast MP has no corresponding VM. Check delayed WAIT and interrupted orders. RANDOM and tag operands, string-vector coercion and dynamically named media still need dependency handling.

Academy MP only. NPC_AI_Stormtrooper and Boba_FireDecide preload weaponTime. PM_Weapon returns before charging or locking, then NPC_ExecuteBState clears the unheld ALT request. Preserve the infantry 1000–2500 ms and Fett 500–1500 ms attempt without a phantom launch or cue. Retain recovery, lane cancellation and post-ATTACK life checks. Require the two-client infantry WEAPON_CUE and E11_LAUNCH check at 2300 ± 2 with damage 10, plus a hard guided attempt before profile credit.

### XL421 Classic bindings and script operands

SET resolves its destination before sampling RANDOM, tag transforms or mixed vector components in instruction order. Both campaigns and Academy MP accept string GET and TAG teleport operands. Academy SP uses the existing guarded saber origin event. No Outcast MP script dispatch or save changes. Check delayed workers and destination ownership live. Dynamic sound names still require media dependency resolution.

### XL422 Controls and contact effects

Q3_SetLoopSound accepts script operands from both campaigns and Academy MP. Trace authored parm and register copies across callbacks before binding a loop through the native campaign audio path. Select the resolved receiver at execution. NULL and NONE stop playback. An unknown sample keeps the previous loop. JK2MP lacks this VM. Check a delayed assignment, a late parm writer, an unknown name and a clear after script conversion. The media linker cannot discover names supplied solely by external callbacks.

### XL423 Classic navigation and actor fields

Q3_Set shares immediate field classification across GET, RANDOM and computed names. Preserve explicit true and false branches for targeting, pain and enemy flags, truth tests for knockback, saber and damage guards, and separate SP inventory and cleanup. FULLNAME applies to Outcast SP and Academy MP. Academy SP retains damage, PVS and radius setters. Check delayed operands and unsupported arena orders. JK2MP has no equivalent VM. Camera, objective and Force order operands and external callback discovery remain partial.

### XL424 Arena controls and NPC playback

Academy MP PM_Weapon scales discharge intervals for Rage and recovery. Preserve guided attempts, grenade windup and burst spacing. A baton swing sounds even on a miss. CG_FireWeapon corresponds to server sound and PVS muzzle events on NPC fire, without replica discharge. Check two clients for one remote cue per shot and E11_LAUNCH at 2300 plus or minus 2 with damage 10, scoped pose, baton miss and no shot on a cancelled guided attempt. Profile credit waits for jkx_npc_replication.py.

### XL426 Arena options and Academy views

ImmediateScriptField now dispatches computed objectives, failure and mission status, camera group membership, follow tag and offset, Force levels and actor restrictions through the existing campaign owners. Academy adds active Power requests. Compare Raven 85f5846 Q3_Interface.cpp 7240 and 7526 with d71d53e code/game/Q3_Interface.cpp 8881, 9263 and 9408. Academy MP retains original warning completion for unsupported server orders per g_ICARUScb.c 5464 and Q3_SetForcePowerLevel. Later OpenJK rank support differs. Outcast MP has no corresponding VM. TestIcarusLiveActorOperands passed. Check delayed expressions live. Named saber swaps, cinematic hand media and external callback discovery remain open.

Academy SP_worldspawn passes fogstart and radarrange before client spawns. Radar already consumes the override. RangedFogIndex selects only the last global volume for a linear ramp. SingleView keeps the arena override during zoom and uses distanceCull as the endpoint. Campaign zoom takes precedence over linFogStart and a restored fixed start ends at opaque depth. Compare codemp/cgame/cg_view.c 2619 and rd-vanilla/tr_shade.cpp 1574 with code/cgame/cg_view.cpp 2118 and code/rd-vanilla/tr_shade.cpp 1814. Native fog texture coordinates, portal rejection and volumetric exclusion follow the active ramp. Q3VolumeTest covers signed start, texel endpoints and zoom clamping. This resolves the MP source decision. Regenerate affected maps and compare global and local fog on Vulkan before visual signoff.

### XL427 Player Setup and shared effects

LinkIcarusRun follows GET operands through target fields and delayed callbacks including the initial BSP value and intermediate script registers. Q3_GetString reads the referenced actor's current targetname. Secondary targets and the camera group remain campaign fields. Outcast MP lacks this VM. A callback introduced only by a user script after export needs a new program source at FindBehaviorProgram. Test by adding an external callback after linking.

### XL428 Classic Setup and arena callbacks

Academy MP g_spawn and ICARUS_PrecacheEnt register all 15 NPC callback slots. Preserve authored names independently of compiled targets. Match g_ICARUScb.c for LOSTENEMY reads and MINDTRICK writes. JK2MP lacks that VM. SP already links the campaign slots. Arbitrary new callbacks supplied after map compilation require the native converter and idProgram owners to resolve transitive dependencies while preserving save function order. Check by supplying a late converted script, assigning USE and DELAYED and saving before invocation.

Compare Academy d71d53e g_ICARUScb.c 1720, 4376 and 5187 and GameInterface.cpp ICARUS_PrecacheEnt. The converter emits initial links, the arena spawner forwards names and functions, and gameplay updates eligible bindings. This does not add missing AI event producers.

### XL429 Academy Profile and flight

Shared SP ICARUS resolves computed hand props and music through the same tables as literals. Academy SP uses ordinary activation for VEHICLE, evaluates security keys on the actor and removes a second saber through equipment dispatch. Academy arena evaluates unsupported operands before completing. Outcast MP has no corresponding VM. Named saber swaps still require an atomic equipment and animation rebind, checked by saving mid-attack across a dual to staff change.

Controlled SP flight now separates timed Academy possession from script and Outcast camera steering. Native physics still owns collision. Check pitch, water drag, gravity and release. Outcast X-wing control needs a vehicle owner for side guns, gravity and camera restoration.

### XL430 Multiplayer titles and NPC cues

Grounded NPC travel applies the duck cap after command scaling. Both Academy modes resolve the equipped crouch walks. Campaign holds BOTH_CROUCH1, arena uses BOTH_CROUCH1IDLE. Q4 owns collision and leg playback. Outcast retains its existing bindings and Outcast MP has no corresponding NPC path. Check 64 ms contact, boot clearance, reverse travel and remote playback.

### XL433 Retry dialogs and contact effects

Shared SP computed NPC orders reach AI_SetActor for firing, forced march, greetings, chatter and subtitles. Academy adds fire without animation, safe removal and Boba jet effects. NPC_BSRemove checks player visibility through later orders. Jet audio and paired loops stay separate from flight and fuel. Academy pose and skin overrides remain open.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL434 Connection and campaign effects

Both campaigns scale direct NPC input by the largest command axis. Grounded backwards running slows only in Outcast. Grounded humanoids retry standing under clearance and hand back the crouch hull on release. Academy keeps crouched idle and suppresses stalled strides after one second while physics continues. Airborne momentum and pilot ownership stay separate. Ankle drift and remote pose measurements remain open.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL435 Downloads and actor presentation

Both campaign ICARUS paths now accept computed Q3_Face holds in seconds including fractional GETs. Academy SP SET_NO_ANGLES clears five procedural joints and blocks fresh head, spine and leg offsets while preserving expression channels, IK and AF. No change to MP dispatch. SET_SKIN and runtime skin dependency discovery remain open.

Release and staged DLL match (AC7D8BF4). Passed 182 retained scene checks, 163 interaction checks, packaged UI validation, all 15 language tables, Raven text, RBSP, combat policy, BSE math and saber sweep. Pending grouped Vulkan checks for Classic package transfers, scripted gaze release during dialogue and reload, turret expiry after PVS re-entry and all three Post runner activations.

### XL436 Classic video and character surfaces

Academy SP SET_SKIN resolves scripted names against generated surface remaps on the current rig. The duelist plan requests separate shader slots for affected models and emits default and possessed Tavion bindings from retail skins. Missing remaps keep the current actor, equipment and animation. Check kor2 transitions and reload after asset refresh.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. The native Academy plan selected two Tavion exports. Isolated output stems each yielded 21 distinct shader slots. Installed meshes were preserved. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL437 Saber setup and actor effects

Both campaigns dispatch sixteen computed NPC orders through the same receiving actor as literals. Resolve lean and LOCKYAW AUTO at execution and preserve integer versus scalar parsing on GET, parameter and random values. Academy MP consumes unsupported orders as server warnings. Verify moving recipients, task replay and corner pursuit. Player yaw lock and the face-move chase consumer remain separate.

Academy MP can start a separate visual rig for a dead player and a copied listen-server body. Contact, velocity and pose selection share the body helpers. Visual AF never replaces the authoritative hull, transfers collision impulses or registers contacts. Stale, hidden, respawned and removed actors drop the visual pose. Verify both solvers and remote life changes. The ownerRagging handoff still needs outgoing-life correlation across snapshots.

Release build and staged DLL match (FF014470FF66). Passed 201 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL438 Paint clock and world effects

Grounded Academy SP forward, reverse and crouched walks retain steering through a held BOTH_CROUCH1 and retry after clearance. The native NPC frame dispatcher avoids repeating frame zero across ticks at a stalled clock. Recheck the next cycle, boot contact and sound availability separately. Correction to XL437 follows idAI::DirectionalTurnToward in AI_Move.cpp, which already consumes face_move_direction.

Outcast SP Kejim Post fuel jets and smoke now use ExportRunnerMedia, ExportRunnerParticles and WriteEffectRunner. Shared jkxEffectRunner follows g_fx splash cadence, loop and jitter. Q3_RemoveEnt cancels pending ticks before delayed removal. Keep queued legacy rvEffect events readable. Check 600 ms jet births, smoke world velocity, sound sets and removal between ticks. Explosion and beam receivers remain separate. Raven 85f5846 code/game/Q3_Interface.cpp and Academy d71d53e SP and MP Q3_RemoveEnt replace the previous think before the 100 ms free.

Release build and staged DLL match (AB43E5D5D461). Passed 215 retained model checks, 163 input checks, saber sweep, combat policy, native RBSP, Raven text and BSE math fixtures. Live Vulkan qualification remains pending.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Outcast Post chamber beam, seven generator lightning and ten explosion placements plus eight Base mousebolts now use ExportRunnerMedia and WriteEffectRunner. RunnerBlast shares material and sound banks by map. Keep actual target beams and legacy save receivers distinct. Compare g_fx fx_runner_use and fx_runner_link in both campaigns. Check independent sound rolls, green endpoint offsets, triggered and repeated activations and spawner delays. Unavailable explode1.efx remains a media dependency.

The linked RUN and actor callbacks share guarded event declarations after a successful append. Independent skip programs retain their guards. The staged Vulkan worker exported Kejim Post and Base with 179 and 182 script runners respectively, zero deferred runners, and scripts of 574,526 and 364,806 bytes under the unchanged 2 MiB limit. Post contains one beam, four electricity, three huge lightning and ten explosion placements from those groups. The isolated export reported unavailable patrol voice 30st3047, Base usable brush 252 and omitted laser traps 1653, 1654, 207, 211, 245, 642, 643, 1030, 1039, 1040. Recheck those dependencies with complete media before qualifying gameplay. The Find Player source check passed separately.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The mission decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

Camera and cinematic gates reject entry. No new script commands. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Academy SP grounded humanoids sample minor radius 16 LOS alerts every 50 ms for crouch (1 in 20), backward walk and friendly forward walk (1 in 10). Accepted running rolls submit radius 128 once. Landing and forced evasions are separate. No stride sound change. Check NPC hearing, sand creature contact and boot placement. Outcast and arena actors lack this branch.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

## XC6 script and death handoffs

In 85f58467 and d71d53e8, CTaskManager resolves GET at execution. Q3_Set installs behavior names and the server loads referenced programs. JK2MP has no corresponding ICARUS path. After ddc4ed990 the world binding table still limited computed assignments. XC6 linked title-qualified overrides under `scripts/jk2/` or `scripts/jk3/` on an authority-side miss. TranslateBehavior validated portable names and used WriteIcarusScriptWithRuns, including the Academy arena whitelist. Only a generated entry point reaches FindTargetScript. Existing compiled map bindings win. A missing program clears the old callback. Failed GET preserves it.

At XC6 the engine passed generated text through game API 74 and CompileBehaviorFile derived private names from file order. The [PK3 library](#pk3-native-program-library) subsequently replaced that runtime translation. Keep matching programs mounted for the lifetime of saves. Archived scripts requiring new sounds, motion assets or unsupported instructions still need conversion. See [live checks](jkx-sourcemap-qualification.md#xc6-script-and-death-handoffs).

Q3_SetLockAngle samples AUTO once and OFF clears the leg override. CG_PlayerAngles uses this for segmented legs. JKX applies it to the Q4 lower body independently of view yaw. Both campaigns use XC2 seat orders for WP_EMPLACED_GUN and both AT-ST weapons. A grant now clears old ammunition debt, entering an emplacement cancels pending portable selection and charge, and the seat reflects idle reserve before the next trigger. NPC turret ownership is unchanged.

Academy WP_SetSaber handles both slots. Literal and computed names now resolve on players and NPCs, including kor2/midboss_ls_2's sith_sword. Validate before mutating, learn styles before rejecting a two-handed secondary and refresh the selected hilt and pose. Unknown custom hilts remain rejected. Academy MP keeps its own equipment orders. XC2 b8ce9c425 already transmitted accepted hull and visibility separately. Replacement and mounted weapon models must also remain hidden between snapshots.

## XC11 scripted equipment and seats

Run `tools/tests/jkx_script_seats.py <Q4> --chair` with the converted Kejim gun available. In Pit and Yavin1b, both player and NPC received emplaced, walker main and side orders. Each reset the reserve to 999 and cleared refill debt. The stored yaw normalized 227 to -133 and cleared on OFF. This checks script state. Turning the legs visually and switching while driving a walker remain separate.

In Pit, Luke took 31 rounds on entry, refilled and fired three shots, leaving 996. The player then occupied the gun at 17600 ms and exited by 18272. Both the script and the native vehicle reports confirmed the handoff. In Yavin1b the player and Rosh accepted single_2 and single_3, then dropped only the offhand on the two-handed dual_1 request. The fixture accepts saved logs via `--replay` with `--mode` and the original chair option.

### CL5 shared event dispatch

The five common/script includes in Entity.cpp retain their original order. VariableEvents supplies ScriptReceiver and includes ActorFields before TargetEvents, PropertyEvents and AffectEvents. Incoming arena script sound also depends on that receiver. JK2SP and JK3SP retain campaign variable storage and JK3MP server scripts retain per-instance keys. The shared owner does not grant JK2MP ICARUS authority. Keep animation, inventory, camera and AI decisions with the branches that select them. See c6c43d5d91, 6364fae13e and the registration table in Entity.cpp. Check target activation, retries and task restore at CL11.

### CL5 placement authority

History 7258e5d0a5 used only the receiver title for teleport and solidity commands. An actor override on a JK2MP map could therefore enter the JK3MP placement path. [ScriptOwnerPlacement](../../src/game/jkx/entity/Placement.h "ScriptOwnerPlacement") also requires world script authority. An actor can restrict arena access but cannot grant it. Both campaigns allow mixed actors. Keep client presentation and named target activation separate. PlacementTest covers both cross-title campaigns, both cross-title arenas, Academy server and client, missing map and unset actor. Exercise retry and non-solid event ordering with the script seats fixture at CL11.

### CL6 campaign view ownership

Both campaign g_active.cpp files restore view control through G_ClearViewEntity and G_SetViewEntity (Outcast 166/192, Academy 214/240). The shared [view command](../../src/game/jkx/sp/camera/PlayerViewControl.inl "idPlayer::Event_SetViewEntity") requires a loaded campaign. It calls [FindTarget](../../src/game/jkx/sp/camera/MouseCamera.cpp "jkxMouseCamera::FindTarget") and initializes the camera only after validating the target. Preserve the targetname search before the mouse alias, original view angles, expiry and jump-to-exit behavior, command suppression and save field order. History 543bbb1483 and fa52caf042 covers both campaigns. Neither arena enters this possession path.

### CL9 arena script dispatch

TargetScriptAuthority and ScriptReceiver admit both campaigns and authoritative Academy arena orders. The runner, field checks and target name lookup now follow those consumers. Preserve the arena sender, campaign named-enemy search and Academy SP pilot choice. The arena world runner fires once after 100 ms in d71d53e8 g_spawn.c, with the sender assigned in g_target.c. See c6c43d5d91 and 6364fae13e.

### CL11 campaign callback replay

Both titles resumed a pending script after save and reload in the [cleanup runs](jkx-sourcemap-qualification.md#cl11-cleanup-qualification). Late linking, reuse, delay, use and nested execution produced the same ordered markers on Pit and Yavin1b. The seat checks independently exercised locking, turning and control release.

### Playtest campaign bindings

The Academy1 scene export validates cast and navigation dependencies
(`75342dadbd`). SceneCast replaces CeremonyCast in `b9f67b098a`. The
ceremony task passes ceremonyExport into the shared animation discovery,
skin planning and model writer. Academy cinematic Jaden uses the cinematic
bank. SET_WINTER_GEAR shares the SP text-boolean parser with SET_NO_ANGLES
and remains outside arena script dispatch. A narrow projected Academy walk
goal may finish directly only when the final hull overlaps the goal
(`67e9036727`). The direct leg preserves progress history.

Academy dialogue lookup uses the sound shader's single source recording
and the selected character's voice dictionary. Cue numbers can change
with runner order. Movie and speech dependencies come from the retail
archive catalogue, with missing transcript placeholders suppressed
(`83f985cce7`). See the [startup and skip review](jkx-sourcemap-qualification.md#campaign-and-cast).

## PK3 campaign and scene linkage

The archive pass checks both titles before looking up map bindings. At
2bfa958120, the standalone runner contract accepted 1,316 of 1,356 Outcast
programs and 1,006 of 1,011 Academy programs. Other contracts include actor
spawn, prop and arena callbacks. Late callback export retained all 2,367
validated sources. Pack writer, journal, scene partition and handler cache
fixtures passed. A standalone translation is separate from loading a scene.

The first linked Academy export supplied the exact runner entry for each
of the 84 previous failures. The 25 originally absent script slots name 13
paths. All 25 and the nine original missing sample diagnostics remained in
the initial rerun. Keep new missing inputs from expanded discovery separate.
Raven SP completes a missing voice task without inventing a subtitle or
redirecting a path. See 3ee2ac6d46 and 2bc98cc44f.

Outcast Doom Comm entity 134 passes GET FLOAT to AFFECT in
`common/affect2_attack_kyle` at byte 8. Raven's CSequencer::ParseAffect
requires GET STRING. Its false return compares equal to SEQ_OK. The first
block end returns from Route before Prime can run either attack. Retain
the invalid receiver diagnostic. Runner timing remains unverified. Yavin Final
entity 449 uses SET_END_SCREENDISSOLVE in `cinematics/cinematic37` at
byte 14231. Both SP renderers retain the outgoing frame before the camera
cut and use the reversed iris mask for 750 ms. At the first survey, native capture
only saw the queued view after the cut. The renderer and cinematic owners
need a prior-frame handoff. Check the outgoing image, music activation at
14284 and the credits after the next one-second wait. This callback
was deferred until the native library pass.

The focused review through 185d760ecf reconciled 241 targets across
112 responsibilities and five reverse fingerprints. The 43 dependent
holds still apply. The schema 6 checkpoint at 8b5467d includes both SP
titles for camera samples and camera path emission. This changes two
sharing classifications without granting runtime credit.

The staged `ilink` comparison against `efull` found 84 exact runner
entries and retained all 34 original missing-input diagnostics. Expanded
linkage exposed another six missing Outcast callback paths and 21 audio
diagnostics (11 distinct Outcast paths and three Academy paths). The
audio count includes repeated call sites and a literal FILENAME operand.
Neither retail sound extension resolves the three additional Academy
samples in T2 Dpred, T2 Rancor and Taspir1. The callback count includes
one actor and five non-actor callbacks. An independent BSP check also
found an absent `yavin_courtyard/console.ibi` on NPC_ImpWorker 1027
outside those diagnostics.

Sixteen additional owner diagnostics fall outside the 84-runner baseline.
Two are the Doom Comm and Yavin Final runners described above. Fourteen
are Yavin Final brush callbacks. Both SP versions of Q3_Lerp2Pos allow
promotion to a mover. `jkxBreakableBrush` currently owns breakage and use
without parametric mover physics. Before admitting these callbacks, check
that a falling brick clears its use script, moves by its authored Z offset
and dies after the shake. Check simultaneous translation and rotation,
invincibility removal and self-kill on thrown brushes. Retain the column
callbacks in this check. Do not treat successful map entry as execution
of these sequences.

## PK3 native program library

At 40db8b5019 and 0a649cf8a8 the native converter translates every
winning PK3 program before BSP selection. The loose export covered
1,356 Outcast scripts and 1,011 Academy scripts. Of these, 28 and two
respectively require a spawn owner for an indefinite patrol. Academy
has 780 arena entries. Outcast MP has no corresponding ICARUS VM.
The title banks referenced 902 and 855 distinct audio samples respectively.

Keep the retail path below `scripts/<title>/` with the extension
`.script`. RUN children sharing a task scope are emitted into their
owner. Scene-specific names, ROFF receivers, cue bindings and skips
stay together in `maps/<title>/<map>.script`. No per-map directory of
fragments is required. An independently callable child keeps its own
entry. A spawn-only function cannot run as a foreground USE callback.
The converter rejects conflicting entry names or unrepresentable
programs. A missing retail sound remains a diagnostic.

FindBehaviorProgram checks scene bindings first, then the title library.
The path-derived function name is independent of request order.
The [startup library](#shared-icarus-startup-library) supplies the declarations
that CompileBehaviorFile previously prepended from each title's `icarus.inc`.
Restore recognizes both path separators. The engine no longer exposes
an IBI translator to the game module. Load matching binaries and rebuild
the old asset banks. Raw bytecode is rejected by the pack writer.

The focused conversion covered Cairn Dock 1's owner-relative interrogator
motion, Doom Comm's invalid FLOAT receiver and Yavin Final's ending.
All three sealed without changes to compiled surfaces, collision or area
counts. The rejected AFFECT issues a diagnostic before either order runs.
The cinematic arms capture of the outgoing frame before starting the
750 ms iris. Verify the actual final shot and credit timing separately.
The [scripted mover pass](#scripted-breakable-movers) covers the 14 brush callbacks deferred here.

At 2fe62fc915 the staged Windows Vulkan runtime entered Cairn Dock 1,
Yavin Final, Doom Comm and Yavin 1b. The staged and linked game DLLs
matched SHA-256 `18FE2511E9F270AA587D3492BC1AC4C19F37D03E0C46855A1479019D56AE9578`.
Both SP games restored the compiled `common/usable` program and passed
the delayed, use and nested callback checks. Academy MP passed the live
callback sequence without a save. The fixture rejects a raw-only IBI.
Every exported path matched its generated entry name. This does not
exercise every generated function in gameplay. Native material, BSP,
Raven text, pack, cache and 15 archive checks passed.

Schema 6 revision 830 at "6cc33fb" refreshed 106 targets and 13 dependency reviews across 58 responsibilities. The focused check reused unchanged bindings and left no pending impacts.

## Shared ICARUS startup library

The original campaign VMs and Academy arena VM install behavior names
on the receiver. JKX keeps that decision in the behavior dispatch and
uses Q4's compiled program for execution. Outcast MP has no corresponding
retail VM. Loading common helpers alone does not grant arena support.

For JKX, idProgram::Startup compiles `scripts/common/icarus.script`
after the normal default program. Its Q4 `#include` loads
`scripts/common/icarus_events.script`. Both files belong to the startup
program before FinishCompilation records the file watermark. Save writes
only later files. Restore therefore replays the scene and late callbacks
without compiling a helper include as a separate saved program.

idProgram::CompileFile accepts title callbacks only on the authority,
normalizes Windows separators and compiles the original generated body.
idCompiler::CompileFile sets `JKX_ICARUS_ARENA` on each JKX multiplayer
parser, including late loads. Rebuild generated map and title scripts
together when switching to this library. Shared events and helper bodies
come from the base JKX content even on a single-title installation.

At `d884e97cfb` the script-only refresh also runs the arena breakable
pass in the same order as full scene conversion. The installer uses
ICARUS handler 5. Schema 6 revision 853 (`81bf711`) reviewed 47 changed
targets, added three startup and mode bindings, and rechecked the Academy
creature profile dependency. The focused check reused 13,969 unaffected
targets and left no pending impacts. These counts describe source review.

Release qualification used LLVM 23.1.7 and the staged Vulkan runtime with
isolated profiles. The linked and installed game modules matched at SHA-256
`7fc21a4ef5d70236d3a690d4327ba68df919ed073aabbe55d0966086c62f6e02`.
The native RBSP fixtures and `jkx-icarus-pack` passed. Native script-only
export refreshed 1,356 Outcast and 1,011 Academy library programs plus
25 Outcast and 36 Academy map programs, including both staged Siege maps.
The 2,428 files shrank from 25,869,211 to 21,608,265 bytes. All nonblank
lines outside the 13,462 removed guard blocks matched. The generated sound
declarations were identical. No geometry or lighting was rebuilt.

With `jkx_late_behavior.py`, fresh Pit and Yavin1b saves restored the
retail usable callback and both late bindings. Each process compiled the
startup root once. Replay skipped both startup files and completed the
delayed, use and child calls in order. The Academy MP contact fixture
passed the same callback sequence through a server runner. Save format
fields are unchanged. The compiled program checksum can change, so this
check does not establish compatibility with pre-refresh saves.

The Yavin1b brush fixture resumed at 37.76 units after loading, reached
96 units at 3.008 seconds and removed the brush. Yavin Final moved and
removed all 14 scripted brushes and reached chained movers 701, 706 and 708.

## Scripted breakable movers

Both SP InitBBrush and Q3_Lerp2Pos paths allow a breakable to move
without losing its behavior set. The converter retains the original
BSP pivot even at zero, plus the source speed, linear flag, damage and
tag parameters. The separate campaign brush receiver uses native
parametric translation and rotation for these callbacks. Its use slot
remains `function`. Ordinary static breakables retain their entity
physics and previous save record. Siege uses its existing receiver.

Both G_MoverPush implementations apply IMPACT on contact, including
a successful push. Only a damageable, non-invincible brush receives the
reciprocal quarter damage. Both SP Kill implementations call the death
function even at zero health. This matters for all three invincible
column bases. Clearing a behavior must affect the next activation
without interrupting the already running sequence.

The isolated 1280 by 720 Vulkan replay in `irisqd.log` armed the outgoing
view with runner 449. With automatic cinematic skipping off, start the
`kyle37_handshake_cam` shot at 30 degrees and dispatch
`icarus_runner_449_affect_13790` to `cinematic37_luke`. Frames 0, 10, 17 and 23 retained
100%, 75.1%, 15.4% and 0% of the distinguishable outgoing pixels,
respectively. The starfield and Project Leads credits followed. This
checks the iris and credits, not the preceding actor choreography.

The Yavin 1b Academy fixture restored the brush at +37.76 units after
0.816 s and reached +96 at 3.008 s with one navigation assignment.
It removed the brush during the return. The controlled test starts
above the authored pivot to distinguish offset from relative movement.

The native export at 2ef2cfb7dc retained four areas with no portal
changes, new primitives or rejected brush callbacks. The original
five throw pivots, six brick offsets and three column offsets were
exercised by `tools/tests/jkx_yavin_brush.py`. All 14 moved and were
removed. The five throws cleared invincibility and turned while
translating. The nine vertical movers cleared USE. Triggering the
linked column chain exposed three more static receivers. After the
converter assigned mover physics, 701, 706 and 708 reached their final
tags with one, two and two move requests respectively. A deferred SET
does not transfer motion to the assigning owner. An immediate RUN
inherits its caller outside AFFECT.

`tools/tests/jkx_campaign_brush.py` covers the Academy restore path.
Both live fixtures used the same staged Vulkan build with game DLL
SHA-256 `6F5E50DFF2170BBA43AC4B041E2AF121EB2A0645E092E33E2B9523AFA18EEDF0`.
These tests activate receivers directly. They do not measure push damage
or establish full mission progression. The separate `YAVIN_FINAL_OBJ1`
action 1 warning on runner 160 remains outside this check.

Schema 6 revision 835 (daccb44) reviewed 21 responsibilities and added
nine target bindings. The focused check left no invalidated axes.
