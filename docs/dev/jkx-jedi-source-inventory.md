# Outcast and JKX Jedi NPC function and variable crosswalk

Source baseline: JKX `7e4bfa8b4`, Outcast single-player OpenJK `260c59c2`. Start here for Luke, Tavion, Desann, Reborn and Shadowtrooper decisions. Use the [saber crosswalk](jkx-saber-source-inventory.md) for shared move execution and contact, the [Force crosswalk](jkx-force-source-inventory.md) for power execution, and the [NPC crosswalk](jkx-npc-source-inventory.md) for inherited orders and perception.

## Q6 reverse decision review

In `4c550b2bb`, `CombatDistance` keeps the shared JK2SP and JK3SP
[`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryForcePower")
decision (`jedi.power-choice`). Only the Academy scepter branch requests
`beam_warmup.wav`. The existing cast, flight and target checks still run first.

JK3SP alone reaches [`TrySpecialJK3`](../../src/game/jkx/jk3sp/ai/JediSpecial.inl "jkxJedi::TrySpecialJK3")
for `jedi.special-phase`. The slam warmup still requires a grounded, ready
Jedi with an offhand scepter. For `jedi.scepter-contact`, `InSpecialMoveJK3`
calls [`ScepterDamageJK3`](../../src/game/jkx/jk3sp/ai/JediSpecial.inl "jkxJedi::ScepterDamageJK3")
once for a latched slam and separately during beam hold. Only the slam
hit uses the new impact sample. The hilt and joint checks still precede
contact. These cue changes leave both decisions with the Academy SP Jedi.

## Q6 Academy audio

Academy SP keeps the scepter timing from `23ef37dcb`. The beam
request starts the warmup with its existing 200 ms offset. The
slam request retains its reach, aggression and random gates. A
confirmed slam plays the item-channel hit before applying damage.
Those direct calls now reference `sound/jk3/weapons/scepter/`.
Recharge retains its looping shader. The duelist bank uses the
same retail sound owner as [selection and NPCs](jkx-presentation-source-inventory.md#q6-academy-audio).
No tactical or MP rule changed.

## Shared SP reaction voice decisions

Source review on 2026-12-16 covers M079 and M080. Both Raven SP titles and their clean OpenJK counterparts share the bodies in `AI_Jedi.cpp`. Their callers still matter. These are source findings without a new audio or combat trial.

**Deflection**. A living NPC can speak only after the deadline, never at equality. Both games draw once from DEFLECT1 through DEFLECT3 and reserve 3000 ms even if the voice request is suppressed. [PlayDeflectSound](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") applies the same strict gate, one bounded draw and deadline, including when [PlayNumberedVoice](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PlayNumberedVoice") returns zero. The native voice channel replaces retail task admission. This matches the registered NPC selection rule. Player entity zero can also consume a retail random draw before G_AddVoiceEvent rejects a missing NPC record. No equivalent player draw or global RNG sequence is claimed.

**Throw resistance**. Both helpers request PUSHFAIL without a random draw and reserve the same strict 3000 ms NPC interval. JKX places the voice branch inside [PlayThrowResistance](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance") after animation admission. Outcast calls the helper unconditionally after the resistance effect. Academy’s `wp_saber.cpp` first requires an absent pusher, the current enemy or a different team. The JKX branch lacks this Academy guard. Protected throw targets can receive the no-penalty reaction from the radius scan without that team test. An allied, non-enemy pusher can therefore consume a voice slot or trigger PUSHFAIL when Academy would remain silent. The standard same-team opponent check in ReceiveForceThrow does not cover that separate path.

The two event names lie outside the retail combat and alert talk ranges. Retail checks a pending voice task. JKX tests whether the actor is speaking. The source matches below describe selection and cooldown, without asserting identical channel scheduling.

## Decision order

In [`Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat"), an active chase jump faces the opponent and returns an attack decision. Otherwise a blocked route can hand the tick to Hunt. On fallthrough, combat timers run before the distance decision. The actor updates enemy memory, checks Grip again because distance can start it, faces, considers evasion, applies movement timers and arbitrates attacks. A distance-phase attack request survives a later hold. These boundaries separate a missing tactical request from a request rejected by movement or saber playback.

## Function crosswalk

The M identifiers correspond to the [saber decision rows](jkx-saber-source-inventory.md#m078). Links below point to the current source definitions. A pairing identifies an owner or a group of cooperating owners. Branch-level evidence is listed separately.

| ID | Outcast SP | JKX owner or helpers | Decision or boundary |
|---|---|---|---|
| <a id="m078"></a>M078 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist"), [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked") | Assets are prepared during conversion. Runtime visibility is actor state. |
| <a id="m079"></a>M079 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance") | Push resistance chooses a reaction and plays its associated sound. |
| <a id="m080"></a>M080 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound") | The actor owns deflection speech and its debounce. |
| <a id="m081"></a>M081 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [`jkxNPC::ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick") | Mind-trick resistance includes actor-specific feedback. |
| <a id="m082"></a>M082 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked") | Cloak and decloak share one state-changing method. |
| <a id="m083"></a>M083 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckCloak") | Eligibility and changing visibility have separate owners. |
| <a id="m084"></a>M084 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression") | Adjust mutable aggression within the actor’s allowed range. |
| <a id="m085"></a>M085 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [`JediRoamAggression`](../../src/game/jkx/ai/JediRoam.h "JediRoamAggression"), [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateGloat") | Roaming and post-kill behavior can each lower aggression. |
| <a id="m086"></a>M086 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RateNewEnemy") | Rate a newly acquired opponent before ordinary combat. |
| <a id="m087"></a>M087 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BattleTaunt") | Chatter and team speech deadlines can suppress a taunt. |
| <a id="m088"></a>M088 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot") | Test whether the direct approach has clearance and support. |
| <a id="m089"></a>M089 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StrafeDestination"), [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot") | Validate an intended step before submitting a native movement goal. |
| <a id="m090"></a>M090 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Hunt"), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MoveToEnemy"), [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase") | A blocked approach may hunt or jump. A successful hunt ends that decision tick. |
| <a id="m091"></a>M091 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork") | Combat distance chooses advance or retreat and delegates the step. |
| <a id="m092"></a>M092 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestStrafe"), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe") | Choose a lateral order separately from executing it. |
| <a id="m093"></a>M093 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AdjustSaberAnimLevel"), [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckDecreaseSaberAnimLevel") | Style selection observes actor restrictions and a change debounce. |
| <a id="m094"></a>M094 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatDistance"), [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat"), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance"), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork") | Distance can request an attack before the final attack decision. |
| <a id="m095"></a>M095 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp "PredictedEnemyPosition"), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance") | Predict the opponent and measure reach in world space. |
| <a id="m096"></a>M096 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceDuelOpponent") | Turn toward the opponent unless another action owns facing. |
| <a id="m097"></a>M097 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TimersApply"), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork"), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe") | Apply held directions and release a rejected lateral step. |
| <a id="m098"></a>M098 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatTimersUpdate"), [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ConsumeSaberEvents"), [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression") | Update roam, strafe and saber-event state before distance arbitration. |
| <a id="m099"></a>M099 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DodgeEvasion") | Instant-shot reaction uses the shooter and hit location. |
| <a id="m100"></a>M100 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionJumpClear"), [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffRunningWall"), [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h "JediWallMove"), [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h "JediButterfly") | Acrobatics require a legal choice and a clear trajectory. |
| <a id="m101"></a>M101 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetDefenseTimers"), [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h "JediReCalcParryTime") | Choose a delay, then store the actor’s defensive deadlines. |
| <a id="m102"></a>M102 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions") | Rank and actor rules influence reaction eligibility. |
| <a id="m103"></a>M103 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h "JediSaberBusy") | Busy-state checks consult the current move and animation. |
| <a id="m104"></a>M104 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo"), [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadIncomingSwing") | Read the incoming blade before choosing a defense. Contact resolution has a different owner. |
| <a id="m105"></a>M105 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionSaber"), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo") | EvasionSaber uses shootingLightning, throwingSaber and the opponent’s approach direction to choose whichDefense. It can request movement or leave the current action running. |
| <a id="m106"></a>M106 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp "FindEnemyInCone") | Candidate selection checks the cone before adopting an opponent. |
| <a id="m107"></a>M107 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatIdle") | Inaction can lead to speech or style decisions. |
| <a id="m108"></a>M108 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackDecide"), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter") | Choose a request. The shared controller determines whether a cut can start. |
| <a id="m109"></a>M109 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckEnemyMovement") | Respond to enemy movement while other actions constrain attacks. |
| <a id="m110"></a>M110 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase"), [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpTrajectoryClear"), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpWithClearance"), [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyJumpCommand") | [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Jumping") handles ongoing jump facing. Select a jump, check its native hull trajectory, and maintain pursuit while airborne. |
| <a id="m111"></a>M111 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat"), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC"), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy") | Actor dispatch, pursuit and combat arbitration span several methods. |
| <a id="m112"></a>M112 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Pain"), [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToPainSource"), [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckPainActions") | Damage classification, pain animation and subsequent recovery are distinct. |
| <a id="m113"></a>M113 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579), [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckForEnemy"), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy") | An alert can change patrol behavior before an opponent is acquired. |
| <a id="m114"></a>M114 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckAmbushPlayer") | The ambush check owns eligibility while the actor is waiting. |
| <a id="m115"></a>M115 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseCeilingHold") | Release a held ceiling pose when the ambush begins. |
| <a id="m116"></a>M116 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestsHiltPickup"), [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateDroppedHilt"), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateDroppedHilt") | The Jedi requests recovery of its hilt. Player equipment has a separate input path. |
| <a id="m117"></a>M117 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FindFollowerEnemy"), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FollowLeaderJump") | A follower may acquire an enemy or jump to its leader. |
| J01 | [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Spawn"), [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h "JediTimerActive") | Distributed initialization and expiry checks. Retail explicitly initializes named timers. Missing integer spawn keys read as zero at the normal JKX timer checks. Individual nonzero or negative defaults must be compared at their readers. |
| J02 | [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467) | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC") | Retail dispatch distinguishes follow-leader behavior from default Jedi behavior. JKX enters via the native actor and dispatches tactical or inherited behavior there. |

The index includes local DuelTraceEnabled instrumentation. Commented retail experiments such as Jedi_FaceEntity do not establish active requirements. The historical source audit records why tracking and flight branches with no live caller were excluded from active-duel gaps.


## Variable crosswalk

| ID | Outcast state or input | JKX state or consumer | Meaning and lifetime |
|---|---|---|---|
| JV01 | [`NPC->stats.aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L238) | [`aggression`](../../src/game/jkx/ai/Jedi.cpp) | Aggression clamps the actor’s current rating between lowerThreshold and upperThreshold. RateNewEnemy weights healthFraction and currentAggression. Read again for approach, retreat and attacks. |
| JV02 | [`NPCInfo->rank`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L350) | [`npc_rank`](../../src/game/jkx/ai/Jedi.cpp) | Rank classification. The JKX accessor translates authored text to a decision rank. |
| JV03 | [`ps.saberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L691) | [`saberAnimLevel`](../../src/game/jkx/ai/Jedi.h) | Current style. Actor identity and rank can limit a requested change. |
| JV04 | [`ps.saberEventFlags`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L797) | [`saberEventFlags`](../../src/game/jkx/ai/Jedi.cpp) | Event bits consumed during combat-timer processing. A flag can influence the next decision after contact. |
| JV05 | [`enemyLastSeenLocation`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L645) | [`enemy.lastKnownPosition`](../../src/game/jkx/ai/Jedi.cpp) | World-space enemy position. JKX guards the write against locked and unsupported origins. |
| JV06 | [`enemyLastSeenTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4320) | [`enemyLastSeenTime / seenDuelEnemy`](../../src/game/jkx/ai/Jedi.cpp) | Last sighting in game milliseconds. JKX also tags the opponent by spawn ID for subsequent hunts. |
| JV07 | [`enemy_dest`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`enemyDest`](../../src/game/jkx/ai/Jedi.cpp) | Predicted world-space destination for this decision tick. A routed goal may differ. |
| JV08 | [`ucmd.forwardmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L507) | [`duel_forwardmove`](../../src/game/jkx/ai/Jedi.cpp) | Signed movement intent. JKX retains the request across decision and native movement ticks. |
| JV09 | [`ucmd.rightmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L508) | [`duel_rightmove`](../../src/game/jkx/ai/Jedi.cpp) | Signed lateral input. The pending native step can be rejected by clearance checks. |
| JV10 | [`roamTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L114) | [`roamTime`](../../src/game/jkx/ai/Jedi.cpp) | Aggression reevaluation. Named game-time deadline. |
| JV11 | [`chatter`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L115) | [`chatter`](../../src/game/jkx/ai/Jedi.cpp) | Speech eligibility. Named game-time deadline. |
| JV12 | [`strafeLeft`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L116) | [`strafeLeft`](../../src/game/jkx/ai/Jedi.cpp) | Left strafe duration. Named game-time deadline. |
| JV13 | [`strafeRight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L117) | [`strafeRight`](../../src/game/jkx/ai/Jedi.cpp) | Right strafe duration. Named game-time deadline. |
| JV14 | [`noStrafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L118) | [`noStrafe`](../../src/game/jkx/ai/Jedi.cpp) | Next strafe eligibility. Named game-time deadline. |
| JV15 | [`walking`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L119) | [`walking`](../../src/game/jkx/ai/Jedi.cpp) | Walk request duration. Named game-time deadline. |
| JV16 | [`taunting`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L120) | [`taunting`](../../src/game/jkx/ai/Jedi.cpp) | Taunt movement and attack restrictions. Named game-time deadline. |
| JV17 | [`parryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L121) | [`parryTime`](../../src/game/jkx/ai/Jedi.cpp) | Guard or counter window. Named game-time deadline. |
| JV18 | [`parryReCalcTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L122) | [`parryReCalcTime`](../../src/game/jkx/ai/Jedi.cpp) | Next defensive reassessment. Named game-time deadline. |
| JV19 | [`forceJumpChasing`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L123) | [`forceJumpChasing`](../../src/game/jkx/ai/Jedi.cpp) | Ongoing pursuit jump. Named game-time deadline. |
| JV20 | [`jumpChaseDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L124) | [`jumpChaseDebounce`](../../src/game/jkx/ai/Jedi.cpp) | Next chase-jump opportunity. Named game-time deadline. |
| JV21 | [`saberLevelDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L131) | [`saberLevelDebounce`](../../src/game/jkx/ai/Jedi.cpp) | Next style change. Named game-time deadline. |
| JV22 | [`noRetreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L132) | [`noRetreat`](../../src/game/jkx/ai/Jedi.cpp) | Retreat suppression. Named game-time deadline. |
| JV23 | [`attackDelay`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L778) | [`attackDelay`](../../src/game/jkx/ai/Jedi.cpp) | Attack eligibility. Named game-time deadline. |
| JV24 | [`gloatTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5080) | [`gloatTime`](../../src/game/jkx/ai/Jedi.cpp) | Post-kill behavior. Named game-time deadline. |
| JV25 | [`noturn`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L134) | [`noturn`](../../src/game/jkx/ai/Jedi.cpp) | Facing suppression. Named game-time deadline. |
| JV26 | [`ps.saberInFlight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L217) | [`SaberInFlight()`](../../src/game/jkx/ai/Jedi.cpp) | Retail flag becomes a derived flight query. Used for attack and hilt-recovery decisions. |
| JV27 | [`ps.saberMove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L782) | [`saberMoves.Current()`](../../src/game/jkx/ai/Jedi.cpp) | Current held move belongs to the shared controller. AI reads it when deciding whether a counter is available. |
| JV28 | [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L753) | [`WeaponBusy()`](../../src/game/jkx/ai/Jedi.cpp) | Related eligibility query. A retail weapon countdown and a JKX busy decision are different representations. |
| JV29 | [`forcePowersActive / FP_GRIP`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L770) | [`gripping`](../../src/game/jkx/ai/Jedi.cpp) | Grip-specific query sampled after combat distance. Other active powers require their own checks. |
| JV30 | [`NPC_class`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L213) | [`npcClass / npc_class`](../../src/game/jkx/ai/Jedi.cpp) | Actor classification. Named boss overrides can also inspect the entity definition. Rank and saber style remain separate inputs. |
| JV31 | [`lower_threshold`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L236) | [`lowerThreshold`](../../src/game/jkx/ai/Jedi.cpp) | Lower clamp for an aggression change. |
| JV32 | [`upper_threshold`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L236) | [`upperThreshold`](../../src/game/jkx/ai/Jedi.cpp) | Upper clamp for an aggression change. |
| JV33 | [`dirEnemy2Me`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2595) | [`dirEnemyToMe`](../../src/game/jkx/ai/Jedi.cpp) | Normalized direction from the enemy to this Jedi during the approach test. |
| JV34 | [`whichDefense`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2681) | [`whichDefense`](../../src/game/jkx/ai/Jedi.cpp) | Local choice used to dispatch or decline a defense. |
| JV35 | [`shooting_lightning`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2599) | [`shootingLightning`](../../src/game/jkx/ai/Jedi.cpp) | Whether this opponent is casting Lightning. |
| JV36 | [`throwing_saber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2598) | [`throwingSaber`](../../src/game/jkx/ai/Jedi.cpp) | Whether the opponent presents an outgoing saber threat. |
| JV37 | [`saberDist`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2699) | [`saberDist`](../../src/game/jkx/ai/Jedi.cpp) | Distance from the incoming saber to this actor in world units. |

The JKX-only fields [`observedBase / observedTip`](../../src/game/jkx/ai/Jedi.h) cache blade endpoints for threat prediction. [`phaseEnd`](../../src/game/jkx/ai/Jedi.h) belongs to the tactical phase. The shared move controller owns the committed move and its animation boundary. Mapping either deadline to every retail weapon timer would confuse two independent decisions.

The actor’s [`Save`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Save") and [`Restore`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Restore") serialize the observed attacker and blade endpoints, controller, style, phase and attack deadlines, and counter flag. Restore also asks the controller to restore its lock pose. These are storage relationships, not a save/load test result.

## Names retained for native responsibilities

`FaceDuelOpponent` turns toward an explicit opponent. The inherited `idAI::FaceEnemy()` issues a native facing command and already has callers on this actor. `WeaponBusy` includes tactical animation holds. `SetDefenseTimers` writes several deadlines, while `JediReCalcParryTime` computes a duration. These names keep callers clear about which operation they invoke.

## Actor-specific branches and evidence

The same combat loop can choose different actions for different actors. The [`rear attack check`](../../src/game/jkx/ai/Jedi.cpp) passes distinct Tavion and Desann flags alongside rank and style. The [`pain defense check`](../../src/game/jkx/ai/Jedi.cpp) passes a Desann override. Shadowtrooper cloaking has its own eligibility check (M083). A Pit fight between Luke and Tavion does not exercise all those branches.

The [active source audit](jkx-sp-sourcemap.md#active-ai_jedi-source-inventory) accounts for retail entries including timer initialization. The [Jedi qualification record](jkx-sp-sourcemap.md#active-jedi-decision-port-qualification-on-41352d598) describes the encounters that actually ran. The later [decision-order audit](jkx-sp-sourcemap.md#jedi-combat-decision-order-2026-12-07) and [navigation corrections](jkx-sp-sourcemap.md#jedi-combat-navigation-corrections-2026-12-07) qualify specific branches. This crosswalk adds source evidence only.

## Definition index

Definitions in the retail decision unit, JKX actor implementation and inline tactics header. Entries outside the functional pairings include support and diagnostic routines. Index membership does not establish a behavioral equivalent.

### AI_Jedi.cpp

- [`DuelTraceEnabled`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L30)
- [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105)
- [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112)
- [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137)
- [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150)
- [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163)
- [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182)
- [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197)
- [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211)
- [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234)
- [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271)
- [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296)
- [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339)
- [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379)
- [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437)
- [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558)
- [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577)
- [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609)
- [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656)
- [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668)
- [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682)
- [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751)
- [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768)
- [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098)
- [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188)
- [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370)
- [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611)
- [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749)
- [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761)
- [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791)
- [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369)
- [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593)
- [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888)
- [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965)
- [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998)
- [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052)
- [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183)
- [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237)
- [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437)
- [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500)
- [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634)
- [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880)
- [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017)
- [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066)
- [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186)
- [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299)
- [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498)
- [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579)
- [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599)
- [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666)
- [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677)
- [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691)
- [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845)
- [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872)
- [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959)
- [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231)

### Jedi.cpp

- [`JediRandomInt`](../../src/game/jkx/ai/Jedi.cpp "JediRandomInt")
- [`CombatPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatPhase")
- [`State_Legs_SaberDuck`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberDuck")
- [`LateralEvasionActive`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LateralEvasionActive")
- [`WallRunSide`](../../src/game/jkx/ai/Jedi.cpp "WallRunSide")
- [`State_Legs_SaberEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberEvasion")
- [`State_Legs_JediJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_JediJump")
- [`State_Legs_SaberSpin`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberSpin")
- [`State_Legs_SaberPain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_SaberPain")
- [`State_Legs_ForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Legs_ForceThrow")
- [`State_Torso_SaberMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::State_Torso_SaberMove")
- [`Spawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Spawn")
- [`Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Event_PostSpawn")
- [`CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckAmbushPlayer")
- [`ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseCeilingHold")
- [`Save`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Save")
- [`Restore`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Restore")
- [`IsShadowtrooper`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::IsShadowtrooper")
- [`SetCloaked`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetCloaked")
- [`CheckCloak`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckCloak")
- [`OnDeath`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::OnDeath")
- [`RejectPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RejectPhase")
- [`StartPhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartPhase")
- [`StartMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartMove")
- [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp "PredictedEnemyPosition")
- [`EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EnemyDistance")
- [`Aggression`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Aggression")
- [`InChaseRoll`](../../src/game/jkx/ai/Jedi.cpp "InChaseRoll")
- [`ProtectedPainLegs`](../../src/game/jkx/ai/Jedi.cpp "ProtectedPainLegs")
- [`HasProtectedPainPose`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HasProtectedPainPose")
- [`CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckPainActions")
- [`PainOnLegsOnly`](../../src/game/jkx/ai/Jedi.cpp "PainOnLegsOnly")
- [`PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayParryKnockdown")
- [`PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlaySaberPain")
- [`Damage`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Damage")
- [`AreAllies`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AreAllies")
- [`ReceivesAlliedHit`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ReceivesAlliedHit")
- [`AlliedSplashDamage`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::AlliedSplashDamage")
- [`RoshTwinPresentJK3SP`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RoshTwinPresentJK3SP")
- [`Pain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Pain")
- [`PlayPainSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayPainSound")
- [`ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToPainSource")
- [`ReadLitThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadLitThrow")
- [`CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckForEnemy")
- [`FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FindFollowerEnemy")
- [`SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberThrowButton")
- [`ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReconsiderEnemy")
- [`RecordOpponentDeath`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RecordOpponentDeath")
- [`BehaviorInterval`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BehaviorInterval")
- [`VictorySpeech`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::VictorySpeech")
- [`UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateGloat")
- [`RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RateNewEnemy")
- [`ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplySpecialMoveDelta")
- [`RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RearAttackWatchPoint")
- [`FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceDuelOpponent")
- [`CanMove`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanMove")
- [`UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateSpinFlip")
- [`HoldingStrongGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HoldingStrongGrip")
- [`CanTurn`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanTurn")
- [`MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MoveToEnemy")
- [`UpdateRunStatus`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateRunStatus")
- [`Rank`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Rank")
- [`StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StrafeDestination")
- [`RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestStrafe")
- [`ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyStrafe")
- [`TryFootwork`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryFootwork")
- [`AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackForEnemyPos")
- [`SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackFromQuad")
- [`SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberAttackForMovement")
- [`CanCounter`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanCounter")
- [`AttackDecide`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AttackDecide")
- [`ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ChooseFlipAttack")
- [`CanFlipOver`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanFlipOver")
- [`CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanStrongJump")
- [`ControlledSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ControlledSaber")
- [`TryAttack`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryAttack")
- [`FixedSaberStyle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FixedSaberStyle")
- [`AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::AdjustSaberAnimLevel")
- [`RecordSaberEvent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RecordSaberEvent")
- [`ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ConsumeSaberEvents")
- [`WeaponBusy`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::WeaponBusy")
- [`CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckDecreaseSaberAnimLevel")
- [`QuickReactions`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::QuickReactions")
- [`ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadIncomingSwing")
- [`SpecialAttackForVariant`](../../src/game/jkx/weapon/SaberOffense.h "SpecialAttackForVariant")
- [`SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockGo")
- [`SaberBlockAt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberBlockAt")
- [`SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SetDefenseTimers")
- [`EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionJumpClear")
- [`JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpTrajectoryClear")
- [`JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffRunningWall")
- [`PlayJumpTakeoff`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayJumpTakeoff")
- [`JumpOffGroundActor`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpOffGroundActor")
- [`JumpFromSupport`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpFromSupport")
- [`JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::JumpWithClearance")
- [`ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyJumpCommand")
- [`LockInput`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LockInput")
- [`PushLockOpponent`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PushLockOpponent")
- [`RequestEvasionPush`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestEvasionPush")
- [`EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EvasionSaber")
- [`CanGuardHeldBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CanGuardHeldBlade")
- [`PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeReaction")
- [`TrySaberMeleeParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberMeleeParry")
- [`DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DodgeEvasion")
- [`SaberStartMissileBlockCheck`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberStartMissileBlockCheck")
- [`TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TrySaberBoltParry")
- [`UpdatePhase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdatePhase")
- [`ForceTrace`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ForceTrace")
- [`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryForcePower")
- [`ResistLightning`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistLightning")
- [`ResistPoseUsesBothChannels`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistPoseUsesBothChannels")
- [`RepelGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RepelGrip")
- [`PushGripCaster`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PushGripCaster")
- [`BreakGrip`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BreakGrip")
- [`HoldForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::HoldForceThrow")
- [`PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayerResistsThrow")
- [`ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ResistJediThrow")
- [`PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayThrowResistance")
- [`ReactToProtectedThrowTargets`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReactToProtectedThrowTargets")
- [`ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReceiveForceThrow")
- [`ApplyThrowVelocity`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity")
- [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::StartForcePower")
- [`ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReleaseGripTarget")
- [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::EndForceChannel")
- [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateForcePower")
- [`TransferHeldHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TransferHeldHilt")
- [`SaberInFlight`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberInFlight")
- [`ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearThrownSaber")
- [`SlapsThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "SlapsThrownSaber")
- [`KnocksAwayFlyingBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::KnocksAwayFlyingBlade")
- [`KnockAwayThrow`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::KnockAwayThrow")
- [`DeflectThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DeflectThrownHilt")
- [`LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::LoseHeldSaber")
- [`DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::DropThrownHilt")
- [`RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::RequestsHiltPickup")
- [`UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateDroppedHilt")
- [`ThrowViewAngles`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThrowViewAngles")
- [`ThrownSaberAim`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThrownSaberAim")
- [`UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateThrownSaber")
- [`PresentThrownHilt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PresentThrownHilt")
- [`ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ClearPathToSpot")
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FaceChaseGoal@1")
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp)
- [`Jumping`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Jumping")
- [`FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::FollowLeaderJump")
- [`ApplyChaseCommand`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ApplyChaseCommand")
- [`ChaseWallLanding`](../../src/game/jkx/ai/Jedi.cpp "ChaseWallLanding")
- [`PreferredChaseArc`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::PreferredChaseArc")
- [`TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TryJumpChase")
- [`ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBladeSocket")
- [`MaxBladeLength`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::MaxBladeLength")
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ReadBlade@1")
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp)
- [`PresentBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PresentBlade")
- [`CurrentBladeLength`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CurrentBladeLength")
- [`UpdateBladeTravel`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBladeTravel")
- [`UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateBlade")
- [`PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayDeflectSound")
- [`PlayLockPushedVoice`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayLockPushedVoice")
- [`ResistMindTrick`](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ResistMindTrick")
- [`PursuitSpeech`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PursuitSpeech")
- [`BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::BattleTaunt")
- [`PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlayBladeSwitchSound")
- [`IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::IgniteBlade")
- [`CombatIdle`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatIdle")
- [`CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CheckEnemyMovement")
- [`Hunt`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Hunt")
- [`CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatTimersUpdate")
- [`CombatDistance`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatDistance")
- [`TimersApply`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::TimersApply")
- [`Combat`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat")
- [`UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::UpdateWallRun")
- [`ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC")
- [`GetWatchPoint`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::GetWatchPoint")

### JediTactics.h

- [`JediRankStyle`](../../src/game/jkx/ai/JediTactics.h "JediRankStyle")
- [`JediOpeningStyle`](../../src/game/jkx/ai/JediTactics.h "JediOpeningStyle")
- [`JediSaberStyle`](../../src/game/jkx/ai/JediTactics.h "JediSaberStyle")
- [`JediLockInput`](../../src/game/jkx/ai/JediTactics.h "JediLockInput")
- [`JediRoamAggression`](../../src/game/jkx/ai/JediRoam.h "JediRoamAggression")
- [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h "JediPositionalLunge")
- [`JediRearTraceRange`](../../src/game/jkx/ai/JediTactics.h "JediRearTraceRange")
- [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h "JediPickBackStab")
- [`JediRequestsGroundedSaber`](../../src/game/jkx/ai/JediTactics.h "JediRequestsGroundedSaber")
- [`JediAllowsLocomotion`](../../src/game/jkx/ai/JediTactics.h "JediAllowsLocomotion")
- [`JediRearAttack`](../../src/game/jkx/ai/JediTactics.h "JediRearAttack")
- [`JediUsesAttackQuadrant`](../../src/game/jkx/ai/JediTactics.h "JediUsesAttackQuadrant")
- [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h "JediAttackFromQuad")
- [`JediBreakGrip`](../../src/game/jkx/ai/JediTactics.h "JediBreakGrip")
- [`JediLateralFlip`](../../src/game/jkx/ai/JediTactics.h "JediLateralFlip")
- [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h "JediTimerActive")
- [`JediWalkButton`](../../src/game/jkx/ai/JediTactics.h "JediWalkButton")
- [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h "JediReCalcParryTime")
- [`JediCloseDefense`](../../src/game/jkx/ai/JediTactics.h "JediCloseDefense")
- [`JediFailedStrafe`](../../src/game/jkx/ai/JediTactics.h "JediFailedStrafe")
- [`JediJumpGuard`](../../src/game/jkx/ai/JediTactics.h "JediJumpGuard")
- [`JediStrongJump`](../../src/game/jkx/ai/JediTactics.h "JediStrongJump")
- [`JediFlipTarget`](../../src/game/jkx/ai/JediTactics.h "JediFlipTarget")
- [`JediTryFlipAttack`](../../src/game/jkx/ai/JediTactics.h "JediTryFlipAttack")
- [`JediInPowerRange`](../../src/game/jkx/ai/JediTactics.h "JediInPowerRange")
- [`JediHoldThrow`](../../src/game/jkx/ai/JediTactics.h "JediHoldThrow")
- [`JediReleaseThrow`](../../src/game/jkx/ai/JediTactics.h "JediReleaseThrow")
- [`JediFlipYaw`](../../src/game/jkx/ai/JediTactics.h "JediFlipYaw")
- [`JediRangedOpportunity`](../../src/game/jkx/ai/JediTactics.h "JediRangedOpportunity")
- [`JediGripThrower`](../../src/game/jkx/ai/JediTactics.h "JediGripThrower")
- [`JediChooseHandPower`](../../src/game/jkx/ai/JediTactics.h "JediChooseHandPower")
- [`JediCanStartChannel`](../../src/game/jkx/ai/JediTactics.h "JediCanStartChannel")
- [`JediMatchSpeed`](../../src/game/jkx/ai/JediTactics.h "JediMatchSpeed")
- [`JediTauntResponse`](../../src/game/jkx/ai/JediTactics.h "JediTauntResponse")
- [`JediGripTaunt`](../../src/game/jkx/ai/JediTactics.h "JediGripTaunt")
- [`JediHitGloat`](../../src/game/jkx/ai/JediTactics.h "JediHitGloat")
- [`JediAttackVoice`](../../src/game/jkx/ai/JediTactics.h "JediAttackVoice")
- [`JediTauntEvent`](../../src/game/jkx/ai/JediAggression.h "JediTauntEvent")
- [`JediPursuitSpeech`](../../src/game/jkx/ai/JediTactics.h "JediPursuitSpeech")
- [`JediCombatIdle`](../../src/game/jkx/ai/JediTactics.h "JediCombatIdle")
- [`JediSwingApproaches`](../../src/game/jkx/ai/JediTactics.h "JediSwingApproaches")
- [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h "JediSaberBusy")
- [`JediLowJump`](../../src/game/jkx/ai/JediTactics.h "JediLowJump")
- [`JediEvasionCharge`](../../src/game/jkx/ai/JediTactics.h "JediEvasionCharge")
- [`JediCanUseWall`](../../src/game/jkx/ai/JediTactics.h "JediCanUseWall")
- [`JediLandingKnockdown`](../../src/game/jkx/ai/JediTactics.h "JediLandingKnockdown")
- [`JediJumpOffDirection`](../../src/game/jkx/ai/JediTactics.h "JediJumpOffDirection")
- [`JediTakeoffClip`](../../src/game/jkx/ai/JediTactics.h "JediTakeoffClip")
- [`JediLandingClip`](../../src/game/jkx/ai/JediTactics.h "JediLandingClip")
- [`JediChaseLanding`](../../src/game/jkx/ai/JediTactics.h "JediChaseLanding")
- [`JediFacingCommand`](../../src/game/jkx/ai/JediTactics.h "JediFacingCommand")
- [`JediFacingEnemy`](../../src/game/jkx/ai/JediTactics.h "JediFacingEnemy")
- [`JediUpdateLastSeenLocation`](../../src/game/jkx/ai/JediTactics.h "JediUpdateLastSeenLocation")
- [`JediRecentOpponent`](../../src/game/jkx/ai/JediTactics.h "JediRecentOpponent")
- [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h "CheckForStrongAttackMomentum")
- [`ThrowRadius`](../../src/game/jkx/ai/JediTactics.h "ThrowRadius")
- [`JediThrowStrength`](../../src/game/jkx/ai/JediTactics.h "JediThrowStrength")
- [`ForceThrowHold`](../../src/game/jkx/ai/JediTactics.h "ForceThrowHold")
- [`JediPainDefenseDelay`](../../src/game/jkx/ai/JediTactics.h "JediPainDefenseDelay")
- [`JediRetryFollowJump`](../../src/game/jkx/ai/JediTactics.h "JediRetryFollowJump")
- [`JediHuntResult`](../../src/game/jkx/ai/JediTactics.h "JediHuntResult")
- [`JediChaseStep`](../../src/game/jkx/ai/JediTactics.h "JediChaseStep")
- [`JediJumpFloorProbe`](../../src/game/jkx/ai/JediJumpPolicy.h "JediJumpFloorProbe")
- [`JediWallJumpEligible`](../../src/game/jkx/ai/JediTactics.h "JediWallJumpEligible")
- [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h "JediWallMove")
- [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h "JediButterfly")
- [`JediDuckDuration`](../../src/game/jkx/ai/JediTactics.h "JediDuckDuration")
- [`JediGuardSide`](../../src/game/jkx/ai/JediTactics.h "JediGuardSide")
- [`JediLateralCommand`](../../src/game/jkx/ai/JediTactics.h "JediLateralCommand")
- [`JediAttackStrafe`](../../src/game/jkx/ai/JediTactics.h "JediAttackStrafe")
- [`JediLockPressChance`](../../src/game/jkx/ai/JediTactics.h "JediLockPressChance")
- [`JediAttackRequest`](../../src/game/jkx/ai/JediTactics.h "JediAttackRequest")

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| JX01 | [`NPC_ChoosePainAnimation`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) | [`jkxJedi::PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::PlaySaberPain"), [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::LoadAnimationLibrary"), [`idDeclModelDef::HasAnim`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::HasAnim"), [`idDeclModelDef::GetSpecificAnim`](../../src/game/anim/Anim_Blend.cpp "idDeclModelDef::GetSpecificAnim") | The JK2 duelist picks BOTH_PAIN2 or BOTH_PAIN3. Appending library animations without indexing left both lookup paths blind. The bridge run used pain at 1680 ms for 600 ms. After indexing, Luke bound BOTH_PAIN3 at 2336 ms through 3286 ms and BOTH_PAIN2 at 5392 ms through 6342 ms. The timestamps are separate runs. This verifies availability and duration, not a particular combat outcome. |

## Academy comparison

Outcast [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) and Academy [`Jedi_Combat`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798). Unresolved for staff and dual wielding. The existing duel fixtures establish single saber behavior only. Source review only.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

### Academy SP autonomous powers

Jedi_CombatDistance → jkxJedi::TryForcePower → JediForceJK3. Under 75% health the far branch compares aggression against 0–20, tests a one-in-three opportunity and checks known Heal, Protect, Absorb and Rage in order. UpdateJediForceJK3 advances the request independently of input. The close Drain decision uses the 64-unit reach and facing gates. The medium branch is partial, pending the complete Academy offensive lottery and boss exceptions. A controlled wounded academy_reborn in Yavin1b with supplied ranks selected Protect at 20576, Absorb at 20864 and Rage at 22368 ms without a scripted cast. These are fixture ranks, not new defaults for the campaign roster. Academy MP remains separate.

Academy escape follow-up. BreakForceJK3 owns the three escape rolls. RepelDrain and RepelGrip resolve initial resistance before a hold. The counter fixture in tools/tests/jkx_academy_force.py measured a native push and immediate channel termination. JK2SP retains JediBreakGrip.

### JK3SP defensive Force decisions

AI_Jedi.cpp Jedi_Pain maps to jkxJedi::Damage and PainDefenseJK3 after hostile health loss. Grip, Drain and Lightning damage can request Absorb. Ordinary damage must exceed the randomized threshold before considering Protect. The attacker type, difficulty, rank and boss draws gate the request. JediForceJK3 also applies the long-range boss restraint against players, with Kyle exempt there. BossCharacterJK3 follows NPC_spawn class and type overrides. BlockLightningJK3 uses the held controller and native view axes. This is source evidence. A scripted attack that removes no health never reaches the pain choice.

Academy saber follow-ups now pass the acting Jedi into the shared controller. The hilt definition supplies maxChain. Rage recovery, active Rage and hilt-specific limits precede common style rules. This does not establish autonomous dual or staff tactics.

## Academy duel baseline

M101 covers the delay calculation separately from the deadlines consumed by SaberBlockGo. In codeJK2/game/AI_Jedi.cpp at 1611, hard difficulty can bypass ordinary delay. In code/game/AI_Jedi.cpp at 2645 that branch is commented out. Dodge and cartwheel use remaining torso milliseconds and take priority over an airborne hilt. The ordinary branch applies class or rank, then evasion. QuickReactions at 2800 includes Alora and shadowtroopers. AttackDecide at 5252 uses a separate boss flag for lock follow-up.

JK2MP uses bot decisions outside this SP call chain. JK3MP game/NPC_AI_Jedi.c at 2278 uses torsoTimer and different base times. Neither MP path inherits the SP change. Existing Force selection is covered by the Force inventory and does not qualify saber arbitration. The pre-extraction native JK2 combat-policy suite passed. No Academy runtime credit follows from these comparisons.

Shared rank gates now live in jkx::JediRankStyle and jkx::JediRankParryTime. Outcast retains its early exits, random draw order and evasion additions.

## Academy combat roster

Run tools/build/convert_yavin.py with the duelists step after installing the Academy player and saber libraries. Q3Duelists.inl reads NPC_stats fields, accumulates repeated saberStyle bits and emits direct academy_ definitions independent of Outcast Reborn. The native job plan shares 17 additional model and skin combinations among 39 actors. The existing academy_reborn brings the totals to 18 and 40. Character identities and classes are independent. Legacy acrobat, fencer and forceuser model skins are absent in the installed Academy reborn folder. No replacement skins were generated. Voice IDs alone do not establish speech playback. The roster fixture checks declarations, not combat.

Academy NPC_Jedi_RateNewEnemy at 689 matches the shared weapon and health rating including the strict 256-unit boundary. Hostile Desann clamps to 5 through 20 and shuts down below 6 using class identity. The other thresholds are 1 through 7 for allies and 3 through 10 for enemies. Pursuit and gloating remain unqualified.

M101 and M102 now dispatch by actor variant. The Academy fixture checks fast-class ordinary parry on hard at 50 ms, medium duck parry at 350 ms, easy jump at 600 ms and dodge before flight. Recalculation and hold deadlines remain distinct. The movement choice itself remains open.

Academy CombatDistance checks spin attacks 6 and 7 before Grip and ordinary Force selection. The rank roll can deliberately decline retreat. AttackDecide uses boss precedence for the lock draw and class identity for counter eligibility. Fixture coverage stops at request selection.

Academy style changes use the authored mask and rank. Staff socket 2 submits history 1 and left socket 1 submits history 8. Active style validation accepts 6 and 7 only on Academy SP actors. Bound hilt entity identities use native saved spawn IDs.

Yavin1b medium, 9.5 seconds per pair against Academy Luke. Dual Reborn and dual Alora played BOTH_A6 cuts and submitted 552 and 568 secondary samples at index 8. Staff Reborn played BOTH_A7_BR_TL and submitted 551 samples at index 1. The earlier single Reborn played BOTH_A2 cuts. Samples establish pose and submission, not which blade caused damage.

Academy named moves now include the Alora spin-throw animation on an eligible throw request, scepter warmup, hold, recovery and slam, and limited Sith sword recharges. Native tag traces sample the current pose only. Paired Kyle grab locks, simultaneous Alora hilt flight, scepter effects, non-actor breakables and linked boss scripting remain open.

Yavin1b medium, Academy Luke against Tavion with scepter. Both Tavion channels entered BOTH_TAVION_SCEPTERGROUND at 20800 ms, end 23500. Luke entered knockdown at 22304 ms, the first 16 ms tick inside the final 1200 ms. Beam damage and recharge are still unverified.

### Academy Cultist Destroyer

Raven AI_Jedi.cpp Jedi_CultistDestroyer, Jedi_Attack, Jedi_CombatDistance, Jedi_AttackDecide and Jedi_InSpecialMove select the melee Reborn by NPC type. JKX bypasses ordinary saber and Force choices, runs on native navigation and commits on integer predicted reach after ally delay. The actor owns the Rage deadline and one-shot guard in saved spawn arguments. The generated native radius damage definition uses the NPC spawn values. The retail force/destruction_exp effect was absent from the installed archives. Its presentation remains open.

In the initial Yavin1b run the Destroyer committed at 24,192 ms at predicted distance 31.17 and killed the nearby opponent at the 26,992 ms deadline. Q4 RadiusDamage counts only multiplayer projectile hits in its optional statistic. The test now compares actual health. Moving the observer away exposed a missing gait delta in the converted profiles. This run establishes terminal timing only.

### Academy combat gait bindings

The previous aliases pointed at stationary player clips. Raven NPC_stats.cpp sets walk and run speeds before applying authored overrides. Native conversion now emits eight shared root-motion clips, with movement bindings keyed by mesh and both speeds. The fixture checks the displacement against frame rate for all 40 actors. In Yavin1b the Destroyer moved from Y -4909 to -4869, committed at 16,352 ms and detonated at 19,152 ms. Luke went from 250 health to -669. Earlier exchanges predate this gait fix. EnemyDistance shares the 300 ms projection in both retail Jedi_SetEnemyInfo callers. The additional striking-range flags still require comparison.

The separate mid-Rage save trial committed at 16,496 ms, loaded the v1834 save and detonated once at the original 19,296 ms deadline. Opponent health fell from 250 to -651.

Jedi_SaberBusy in both SP trees uses a strict 300 ms cutoff, the level-three strong style and the same move categories. The shared JKX predicate receives the quick-reaction exemption from SaberBlockGo. Extra Academy animation categories need individual review. Native checks exercise 300 and 301 ms.

Academy Jedi_SaberBlockGo selects the low-threat butterfly after a normal jump draw for Tavion, Alora and Shadowtroopers. Alora then rolls for BOTH_ALORA_SPIN before the left/right draw. Script restrictions, active Rage and Rage recovery preclude those acrobatics. Native fixtures check draw bounds, sequence and busy rejection. In-game selection of the spin remains unverified.

### Jedi qualification on the staged Academy profiles

The common direct path rule uses the same raised hull, target exception and floor probes as both Jedi_ClearPathToSpot functions. Q4 executes collision and AAS routing. Jedi_Hunt in Academy adds a 40-unit goal radius. The current native MoveToEnemy path has no explicit matching arrival policy. Jedi_Strafe excludes the Destroyer in Academy. Both games reverse the initial side on failure and use separate walking and cooldown deadlines. Full pursuit and strafe equivalence remains open.

The active Yavin1b medium fixture ran two Luke exchanges and one player input exchange for each of Reborn New, Dual and Staff. All nine actors played attacks and submitted powered blade passes. In the final trace, 885 offhand pose samples and 883 reverse staff samples generated 34 index-eight and 60 index-one passes. Eight body damage records affected the two dual NPCs and one Luke. This does not isolate a secondary blade kill or demonstrate damage in every exchange. The player runs check input and target recognition with player damage disabled.

Of 47 attacks and 30 starts with another recorded bind, the following ended early. Each recorded blade_contact. This check covers successive binds, excluding final unpaired clips and direct animation writes outside the controller.

| Actor | Original | Expected end ms | Replacement ms | Next |
|---|---|---:|---:|---|
| First dual Reborn | BOTH_S6_S6__L | 24874 | 24768 | BOTH_H6_S6_BR |
| First staff Reborn | BOTH_A7_T__B_ | 29708 | 29504 | BOTH_V7_T__S |
| First staff opponent Luke | BOTH_A2__L__R | 32352 | 32320 | BOTH_B2__L___ |
| Second staff Reborn | BOTH_A7__L__R | 51836 | 51680 | BOTH_V7__L_S |
| Dual Reborn against player | BOTH_A6_T__B_ | 62876 | 62656 | BOTH_D6_TR___ |

Easy and hard Alora dual samples showed style-six attacks and five parry records each. Neither sample proves reaction timing or spin selection. Pit2 Academy Luke and Outcast Tavion opened in styles 2 and 5, targeted each other and exchanged damage. Tavion reached negative health at 5776 ms. The Pit bridge test observed an 80-unit separation at 704 ms and a hit at 2304 ms. Both actors survived the 30-second limit. The walkway fight ended with Luke dead without the required paired ledge sample. Jan rounded the shuttle crates on Kejim Post and finished 165.5 units away.

At this checkpoint the open list included the full Force and saber arbitration matrix, wall-assisted evasion, equipment changes, paired Kyle grabs and counters, both-hilt flight, Sith sword recharge qualification, full speech sets, saber and special-action restoration beyond the Destroyer, and the linked encounters deferred by design. The isolated actor tests do not establish mission spawning, broader MP behavior or campaign completion.

### Academy wall evasion

Jedi_CheckFlipEvasions raises the lateral hull floor by STEPSIZE. Academy checks noCartwheels, noWallRuns and noWallFlips on both equipped hilts and uses the class identity for Desann. Actor bindings include all eight lateral wall clips. Same-side low threats can request a mid-run dismount only after 400 ms and before the last 400 ms. Native physics still checks the wall, support and water. A binding check alone does not establish a successful jump.

### Dual saber flight

Academy Jedi_Combat, PM_WeaponLightsaber, cg_players.cpp and wp_saber.cpp agree that only saber zero flies. A lit bound offhand keeps its own index-eight history and action channels while the primary guides and returns. A staff rear blade belongs to the thrown hilt. The previous request for two independently airborne sabers is superseded by this source comparison. Alora retains her dedicated launch animation.

### Force and saber arbitration

Academy Jedi_CombatDistance now uses rank and class chances, power knowledge, Pull, Lightning, ranged Drain, Grip and throw order. Active casts and ally delays suppress new attacks. Native tests cover scale precedence and inclusive Grip angles. Live draw order remains unqualified.

### Kyle grabs

Academy NPC_spawn sets spawnflag 1 for kyle_boss. Kyle_TryGrab tests rank-independent range and ground support, then tests the hand at the last 200 ms. The two paired branches require an active held controller on each side. Unarmed and holstered victims remain open. The native range fixture covers distance, height and hand boundaries.

Staged tests verified 40 profiles across 18 model and skin bindings, including Force and wall clips. All six Jaden family declarations have the paired victim clips. Academy Luke and Outcast Tavion targeted each other on Pit2. The trace showed style 2 on Luke and styles 1 and 5 on Tavion. These observations establish dispatch, without qualifying a particular rare move.

Five fresh medium Yavin1b close starts each spawned boss Kyle at captain rank and style 3 against Academy Luke. No grab request or pair occurred. At 53328 ms Luke accepted a throw at predicted reach 177.7. Live Kyle pairing, offhand strikes during flight and wall releases remain unverified.

Academy NPC_spawn sets NPCAI_HEAL_ROSH, SCF_DONT_FIRE and count 100 for both Kothos profiles. The native duelist job resolves their actual reborn_twin mesh and the Dark Rosh healing bindings. The Kothos_PowerRosh call in Jedi_InSpecialMove is commented out in Academy. Do not grant passive Force regeneration from that unused function.

### Academy linked healing

Raven `Jedi_InSpecialMove` → `Kothos_HealRosh` maps to [UpdateTwinsJK3](../../src/game/jkx/jk3sp/ai/Kothos.inl). The shared damage hook limits a lethal hit to one remaining health while a living ally is available. The helpers use the saved pulse budget and cooldown, native eye traces and an optional matching encounter key. Passive Force transfer is commented out in Academy. Active healing takes priority over retreat. The native policy checks distance, visibility, difficulty and cooldown boundaries. No new save fields or network messages.

Staged Yavin1b, medium, `tools/tests/jkx_academy_jedi.py --twins` with the Q4 path supplied restored 1 → 60 in ten pulses. With `--reload`, both actors restored 1 → 240 in 49 pulses across a mid-heal save, with one stop request. Retreat point scoring, counter powers, beam presentation and phase scripts remain unqualified.

### Forward locomotion and saber state

2026-12-15. [SaberGait](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::SaberGait") reads the current style, independent of the requested next combat style. See the [SP gait comparison](jkx-npc-source-inventory.md#saber-dependent-forward-gait) for Kejim evidence. Player command and multiplayer gait owners are unchanged.

### Academy duel outcomes

[Combat](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::Combat") exits after a successful blocked-path hunt. In ordinary combat, [CombatTimersUpdate](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::CombatTimersUpdate") refreshes roam and strafe deadlines and consumes saber events before distance selection. The distance phase can request an attack. The caller samples Grip again before facing and attack arbitration. Scripted movement retains ownership over lateral steps.

The register now distinguishes a 300 ms enemy projection from complete field-of-view decisions, a lateral request from a successful sidestep, and attack requests from playback admission. Style restrictions apply to the actor’s equipment. Only the primary hilt flies, as established above. Full random ordering, special evasions and boss hit exceptions remain unqualified. These are source conclusions without a new duel run.

## Outcast single-player reconciliation

The Luke, Tavion and Desann spawn functions choose fixed NPC types and saber models. [ExportJK2Duelist](../../src/tools/q3converter/Q3Convert.cpp "ExportJK2Duelist") resolves named definitions from retail records. The existing named Pit declarations do not establish parity for the generic Jedi and Reborn spawnflag choices or random Shadow Trooper fallback. Spawn binding remains partial. No new encounter evidence.

## Four-way Jedi decision review

The following blocks compare Raven Outcast 85f5846 and Academy d71d53e against OpenJK 260c59c2 and JKX. Outcast MP has no independent campaign Jedi dispatch. Its player dodge is reviewed separately. Academy codemp has a real NPC_AI_Jedi.c path, but the JKX Academy actor specialization requires JK3SP in jkxNPC::AcademyBehavior. A shared class or bot command alone does not establish an Academy MP NPC route. The missing entries here refer to that integration. They do not measure player abilities. All checks below describe future regressions unless historical evidence explicitly says otherwise. This pass only compiled the module.


### Jedi aggression

Mapped blocks `jedi.aggression.sp.1`, `jedi.aggression.sp.2`.

**JK2SP, JK3SP** Add the signed change before clamping. JK2 reads definition limits with team defaults. JK3 dispatches by team and Desann class. Check allies at 1–7, enemies at 3–10 and hostile Desann at 5–20. Ally status takes precedence in Academy. Outcast conversion supplies the hostile Desann limits.

**JK3MP** NPC_AI_Jedi.c 863 uses NPCTEAM_PLAYER and the same bounds. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven AI_Jedi.cpp 197/616. OpenJK retains the limits. Block history 1e5fe885a separates Academy class checks from the Outcast spawn values. The FIXME to derive limits from starting stats remains a design question.

### Jedi erosion

Mapped blocks `jedi.erosion.sp.1`.

**JK2SP, JK3SP** Patrol and following lower aggression by one when roamTime expires without an enemy. Gloating with a blade lowers it by three. Renewal draws 2000–5000 ms. The separate idleBlade decision stops maintaining ignition below four, or six for Desann. Compare patrol disabled, watching, victory and scripted saber control at the boundary. JK2 switches the blade and sound directly while Academy calls WP_DeactivateSaber.

**JK3MP** Academy MP 900 also deactivates at low aggression. OpenJK changes the NPC context access. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

M085. Raven SP 234/653. The previous JediRoamAggression candidate raises pressure during combat. JKX 31f965074 and a7ae6efcb instead bound the idle decision. Follow 1e5fe885a and b66bbbc98 for the downstream blade and script override.

### Jedi enemy-rating

Mapped blocks `jedi.enemy-rating.sp.1`.

**JK2SP, JK3SP** On a changed spawn identity, average current aggression with own health scaled against 200 and enemy weapon pressure, round up, clamp and defer chatter for 4000–7000 ms. At 256 units the blaster contribution falls from eight to two and the health term reverses. Repeat with a saber and verify the same target cannot reroll the deadline.

**JK3MP** Academy MP 914 reads currentOrigin through the server entity and rates the same three terms. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

M086. Raven NPC_Jedi_RateNewEnemy 259/667 is unchanged in OpenJK. JKX 78cf7d852 and 7df69b1fc track the name changes through e4998693f weapon identity resolution.

### Jedi taunt

Mapped blocks `jedi.taunt.sp.1`.

**JK2SP** CombatIdle requests a line after the chatter gate. The one-in-four draw precedes strict actor and team speech deadlines. Only the trainer can taunt during allied practice. A successful line blocks both speakers for 6000 ms and renews chatter for 5000–10000 ms. Compare equality at the deadlines.

**JK3SP** Academy reaches the same team gate through CombatIdle. Raven additionally rejects Rancor, Wampa and Sand Creature targets and extends Rosh chatter. JKX can request speech against those creatures and renews Rosh at 5000–10000 instead of 8000–20000 ms. Check an admitted draw with each creature and Rosh separately.

**JK3MP** Academy MP 980 retains the ordinary training branch and 5000–10000 ms interval. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 302/732. OpenJK retains the Academy exceptions. JKX d09b7ff36 introduced team speech and ba732a4e8 added pursuit speech separately.

### Jedi timers

Mapped blocks `jedi.timers.sp.1`, `jedi.timers.sp.2`.

**JK2SP** NPC_SetMiscDefaultData calls Jedi_ClearTimers. JKX missing timer keys read zero. CombatTimersUpdate renews roamTime, considers a strafe or noStrafe and then consumes blade events before distance. Check a fresh actor against one with authored timers. An absent key and an explicit reset need not agree. Verify one random draw on strafe admission.

**JK3SP** The regular pressure helper stops at WP_ROCKET_LAUNCHER. Academy also lists WP_BLASTER_PISTOL and WP_CONCUSSION. Destroyer dispatch occurs earlier in ThinkNPC. With an expired enemy attack deadline inside 256 units the two additional guns can lose both aggression increments. Compare the same input against a blaster before strafe and event consumption.

**JK3MP** Academy MP 4015 gains the Cultist Destroyer +5 early return in OpenJK. Keep this delta separate from the original Academy SP branch. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 3194/4909. JKX e4998693f supplies the weapon range, 7df69b1fc consumes events. Spawn aafb2c142 sets firstThinkTime and style but has no wholesale Jedi_ClearTimers equivalent.

### Jedi prediction

Mapped blocks `jedi.prediction.sp.1`.

**JK2SP, JK3SP** Combat projects the opponent by 300 ms. JKX uses velocity in world units per second and adjusts non-actor elevation using the two hull bottoms. For an actor, subtract blade reach, 1.5 times the hull radius and 16. Repeat near zero with a non-actor and an Academy Destroyer. The reach estimate alone does not establish Academy striking-range flags.

**JK3MP** NPC_AI_Jedi.c 3711 also receives 300 ms. Check playerState velocity and MP blade length independently. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 2924/4488, unchanged in OpenJK. JKX 04549bc70 projects motion and 3fca9b02a handles the Destroyer exception. Raven flags the omitted hand offset and multiple blade lengths as a FIXME.

### Jedi clear-path

Mapped blocks `jedi.clear-path.sp.1`.

**JK2SP, JK3SP** Before hunting, sweep a step-raised hull toward the projected destination. Reject initial solids and allow contact with the actual opponent. Sample support at body-width intervals with 18 units uphill or 64 otherwise. Probe a gap shorter than a stride at the endpoint separately because Raven assumes the target is supported.

**JK3MP** Academy MP 1020 also separates the direct trace from the floor test. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 342/790. OpenJK expands trace arguments. JKX 78cf7d852 uses native bounds and a separate overlap query.

### Jedi step

Mapped blocks `jedi.step.sp.1`.

**JK2SP, JK3SP** StrafeDestination converts signed commands to a world endpoint at half scale. ProbeGroundMove tests lateral travel with monster clip, then support without it. Below 60 percent travel accept only a goal or opponent hit. Otherwise compare lower goals and a drop beyond four steps. The move order is issued later.

**JK3MP** Academy MP 1079 also separates obstacle and drop rejection with command reset controlled by the caller. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 400/848. JKX 97db62f22 moved the ground test under jkxNPC. OpenJK trace edits do not resolve native differences at sloped landings.

### Jedi strafe

Mapped blocks `jedi.strafe.sp.1`.

**JK2SP, JK3SP** Pressing a lock win against a hurting enemy or either live strafe timer vetoes selection. Draw duration and side before probing, then try the opposite side on obstruction. If both sides fail, issue no new order. On success write the selected side and noStrafe extension plus walking only when requested. Check duration and random stream separately for evasive and walking calls.

**JK3MP** Academy MP 1876 preserves the lock-win veto and opposite-side retry. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven 1061/1964. JKX 3a900a4de keeps the request separate from navigation. The source and OpenJK one-side retry are distinct from an unconditional lateral command.

### Jedi direction

Mapped blocks `jedi.direction.sp.1`, `jedi.direction.sp.2`.

**JK2SP, JK3SP** After facing and evasion, TimersApply filters the turn angle and ApplyStrafe updates moveleft, moveright and movecenter. Recheck the resulting step before MoveTo. Block a previously valid strafe. Clear both lateral orders and cancel only a matching opponent and deadline. Verify an unrelated script goal survives. Forward and backward debounce remain a separate comparison.

**JK3MP** Academy MP 3824/3955 modifies user commands before final movement validation. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 3009/4670 and 3140/4849. JKX f7ec2cda2 orders timer application, a95264686 owns cancellation. OpenJK preserves the SP timer application bodies.

### Jedi facing

Mapped blocks `jedi.facing.sp.1`.

**JK2SP** Combat rechecks strong Grip and noturn before turning. RearAttackWatchPoint reflects the opposing eye point for the three backward leg clips when the saber is held. Check entry and exit during a backward stab and in-flight saber. Native yaw and animated aim have separate owners.

**JK3SP** Academy also selects lateral kick orientations in Jedi_FaceEnemy. The shared rear-attack check covers three backward clips. Check BOTH_A7_KICK_R and BOTH_A7_KICK_L against a side target. The ordinary face request can turn toward the target instead of aligning the kick. Check Boba lead in the pilot path separately.

**JK3MP** Academy MP 3747 has its own view-angle and command handling. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 2957/4580. OpenJK retains the side kick tests. JKX a4746a059 introduced the rear-attack watch point.

### Jedi hunt

Mapped blocks `jedi.hunt.sp.1`, `jedi.hunt.sp.2`, `jedi.hunt.sp.3`, `jedi.hunt.sp.4`, `jedi.hunt.sp.5`, `jedi.hunt.sp.6`, `jedi.hunt.sp.7`.

**JK2SP** Outcast tests a visible or recently seen jump before macro navigation. Hunt pairs a blocked destination with its original goal before MoveToEnemy replaces the order. Admitted routes or a deliberate hold end the tick. A failed jump may fall through to ordinary combat. Check a falling hunter with an expired chase deadline for a second launch.

**JK3SP** Academy SP Jedi_Combat leaves the direct and blocked NPC_TryJump calls commented out. JKX Hunt can call TryJumpChase in both places. Across a low obstruction a visible Academy enemy can provoke an extra launch and an early return. Compare a grounded Jedi facing that enemy with an otherwise identical Outcast actor. Preserve unrelated follower jumps.

**JK3MP** Academy MP retains live Jedi_TryJump calls for both opponent and temporary goal. Do not infer the SP branch from codemp. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven Hunt 572/1012 and MP 1253. OpenJK keeps the Academy SP exclusions. JKX e9df7390f, 4e99eeb16 and 940509315 separate route selection, chase admission and hull validation. The extra call originates in Combat and Hunt, not in the native jump integrator.

### Jedi combat-order

Mapped blocks `jedi.combat-order.sp.1`, `jedi.combat-order.sp.2`, `jedi.combat-order.sp.3`.

**JK2SP** ThinkNPC dispatches Combat. An ongoing chase can request an attack, successful pursuit returns HOLD and a failed hunt reaches timers and distance before sight refresh. Keep grounded lastKnownPosition separate from enemyLastSeenTime. Verify blocked falling, a newly started Grip and an existing distance attack against the controller.

**JK3SP** Academy wraps pursuit, timers and distance in the allyJediDelay gate. JKX checks that deadline at attack arbitration after those phases. With a live delay and expired roamTime, JKX may change aggression or issue pursuit even though the ordinary attack is held. Compare goal and timers before testing the final request.

**JK3MP** Academy MP routes NPC_BehaviorSet_Jedi into its NPC default and attack chain, separate from player prediction. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

M111. JKX f7ed76bd2 and 5918f2aba separate combat and retargeting. The active Academy gate is present in Raven and OpenJK. A late attack veto cannot undo an issued goal.

### Jedi distance

Mapped blocks `jedi.distance.sp.1`, `jedi.distance.sp.2`, `jedi.distance.sp.3`.

**JK2SP, JK3SP** CombatDistance may restore the blade at taunt expiry or set a pull attack. Academy tries specials before ordinary powers. TryFootwork can still act during torso cuts. Retain the distance request when AttackDecide returns HOLD. Compare noRetreat and a committed counter before interpreting movement. Recheck with Grip beginning during this phase.

**JK3MP** Academy MP 1413, 1300 and 1312 use server commands and separate retreat and advance decisions. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 731/1317. OpenJK retains the Academy Heal, Protect, Absorb and Rage conditions across whitespace edits. JKX aafb2c142 and e63a82559 split special selection from movement. Check full-body reservations before issuing an advance.

### Jedi attack

Mapped blocks `jedi.attack.sp.1`.

**JK2SP, JK3SP** AttackDecide checks the target and lock before selecting press, counter or ordinary reach. A successful 0–30 roll clears the lock win, resets the parry and sets noRetreat for 500–2000 ms. TryAttack submits the request. Compare the owning enemy spawn ID, boss rank threshold and a still-paired opponent. A press request alone cannot establish controller acceptance or attack playback.

**JK3MP** Academy MP 4287 uses saber event flags, class and rank before reach and parry checks. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 3457/5194. Academy includes a Destroyer reach check at 32 in AttackDecide. JKX dispatches it earlier in ThinkNPC. Follow e63a82559 and 4e99eeb16 through the shared controller. Keep the ally delay discrepancy under jedi.combat-order.

### Jedi style

Mapped blocks `jedi.style.sp.1`, `jedi.style.sp.2`, `jedi.style.sp.3`.

**JK2SP** Outcast applies authored overrides first, including Desann and Tavion. Active attacks, throws and busy weapons renew the debounce. Check a busy blade against an expired timer. Only an uncommitted move can change the active animation level immediately.

**JK3SP** Academy filters the request by known styles and rank, with fixed and unrestricted cultist branches. The equipped style can extend to staff. Check an unknown style against the current one and a fixed cultist against cultist_saber_all. The shared idle draw still requests 1–3. Check Force focus separately from weapon busy.

**JK3MP** Academy MP 1327/1396 uses its own style and weapon timers. Compare allowed styles independently of player input. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 645/1125 and 714/1211. OpenJK retains both SP decrement bodies. JKX 4e99eeb16 filters equipment and 1882bb22a records the release deadline.

### Jedi idle

Mapped blocks `jedi.idle.sp.1`.

**JK2SP** An ordinary HOLD enters CombatIdle. Parry, flight, chatter and aggression gate the choice. A lowering gesture reserves 5500 ms. Compare blade state, team speech and next chatter deadline for silence, voice only and gesture. Style decay has a separate owner.

**JK3SP** Academy rejects Rage and recovery, scepter possession and Sith sword before spending the idle draw. Staff also restricts blade shutdown. JKX passes no equipment or Rage state to JediCombatIdle. At an eligible HOLD check whether the actor lowers the blade or speaks when Raven would return.

**JK3MP** Academy MP 4223 includes a Rage gate. Its conditions do not establish SP equipment exceptions. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven 3394/5118. JKX a7ae6efcb manages named deadlines. Compare the entry guards in OpenJK with the shared caller before adding any new timer.

### Jedi enemy-motion

Mapped blocks `jedi.enemy-motion.sp.1`.

**JK2SP** The combat tail can check an opposing flip, wall move or backstab even when it withholds an attack. Actor identity and the enemy assignment filter the request. Compare an airborne wall flip at 256 units with a rear stab between 64 and 256. A movement response does not imply a counterattack.

**JK3SP** Academy non-boss defenders can deliberately advance into a qualifying kick or grounded hilt bash. JKX checks flip, wall and backstab clips after requiring a reciprocal target. A multi-direction kick without reciprocal targeting can leave the defender still. Compare BOTH_A7_KICK_RL and BOTH_A7_HILT with and without the boss flag.

**JK3MP** Academy MP 4865 has its own opponent movement logic and command clearing. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven 4023/5361. The Academy comment explicitly calls for running into the kick. OpenJK preserves this intent. JKX bb5b7b5a8 covers the Outcast response set.

### Jedi cone

Mapped blocks `jedi.cone.sp.1`.

**JK2SP, JK3SP** The SP missile reflection search passes a 0.3 dot threshold. JKX scans the opposing actors, filters bounds, PVS and trace, and otherwise retains the fallback. Raven assigns bestDist to dist instead of updating bestDist. This preserves the last eligible candidate. Compare two visible targets in reversed enumeration order and an occluded third.

SP 2847/4411. OpenJK preserves the reversed assignment. JKX 7d05a5d0b keeps the result under the saber controller. Q4 team enumeration can differ from the Raven entity list. Academy MP only defines the search.

### Jedi quick-reaction

Mapped blocks `jedi.quick-reaction.sp.1`, `jedi.quick-reaction.sp.2`.

**JK2SP** QuickReactions admits Tavion, a Jedi commander or qualifying saber defense. Check rank and class together. Defense two needs hard difficulty. Defense three also works on medium.

**JK3SP** Academy adds Alora and the Shadow Trooper to Tavion before the same commander and defense checks. Check each class with zero defense on easy against an ordinary Reborn. A quick reaction only bypasses the busy test.

**JK3MP** Academy MP 2391 names Tavion and the Jedi commander without the two extra Academy SP classes. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 1712/2724 unchanged in OpenJK. JKX 1882bb22a supplies FastParryJK3.

### Jedi busy

Mapped blocks `jedi.busy.sp.1`.

**JK2SP, JK3SP** At a melee threat SaberBlockAt reads the live torso end time, current move and actual pose. The busy classifier combines a strong cut, spinning or special pose and broken parry. Compare 300 and 301 ms with quick reactions disabled. A plain bounce alone is not in the Raven busy set. Check the separate in-flight and missile gates before treating a busy result as rejection.

**JK3MP** Academy MP 2403 reads torsoTimer, not a local animation handle. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 1724/2736 and OpenJK keep the strict threshold. JKX 6ba2bcec9 owns the predicate, 0c3ace3cc its live inputs.

### Jedi parry-delay

Mapped blocks `jedi.parry-delay.sp.1`, `jedi.parry-delay.sp.2`.

**JK2SP** The Outcast skill shortcut can precede dodge duration. SetDefenseTimers only extends saberDefenseDebounce and returns early for a missile. Check Tavion on medium and a hard ordinary actor before comparing rank rolls. Compare blade parryTime separately from missile cooldown.

**JK3SP** Academy uses remaining torso time for dodge or cartwheel and 50–150 ms for an airborne saber. Ordinary parries start at 400, 200 or 100 ms by skill before rank and evasion adjustments. Check a fast class and a lieutenant junior grade with draws zero and one. The hard-skill shortcut is commented out in Academy SP.

**JK3MP** Academy MP 2253 has a live realistic-combat switch and a separate player debounce table. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 1574/2565. OpenJK removes the empty medium-speed assignment and negates the condition, still halving on a zero draw. JKX 40aa35480 and 1882bb22a separate rank scaling and title timing.

### Jedi block-choice

Mapped blocks `jedi.block-choice.sp.1`, `jedi.block-choice.sp.2`.

**JK2SP, JK3SP** ReadIncomingSwing records samples between decisions. SaberBlockGo checks approach against the body axis before SaberBlockAt projects eye-relative height and side. A request does not resolve a contact. Compare an approaching cut, discontinuous pose and retreating tip. Academy searches multiple active blades for the closest sample. The single observed pair cannot demonstrate offhand coverage.

**JK3MP** Academy MP 3091/2433 separates blade sampling and directional block selection from authoritative contacts. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP Jedi_SaberBlock 2328/3780 and Jedi_SaberBlockGo 1754/2872. The similar JKX name SaberBlockGo covers the approach test, not the entire Raven quadrant choice. Follow 6438c2a8f, 8d1407a5d and 0c3ace3cc.

### Jedi evade

Mapped blocks `jedi.evade.sp.1`.

**JK2SP, JK3SP** The caller guards pairs and lock advantage, interrupts taunting on a thrown saber and tries a readable swing. EvasionSaber then weighs lightning, attack and approach against heading and aggression. Check a non-attacking approach against lightning and an incoming throw. A failed chance or direction test can legitimately leave the pose untouched. Compare Academy offhand defense while the main blade is in flight.

**JK3MP** Academy MP 3328 uses its own NPC state and server timing. A player block is not this decision. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 2552/4058, JKX 6438c2a8f. Separate the predicted threat from the shared resolver and inspect the first changed defense request before judging damage.

### Jedi flip-clearance

Mapped blocks `jedi.flip-clearance.sp.1`, `jedi.flip-clearance.sp.2`.

**JK2SP, JK3SP** The lateral probe chooses free space or a possible wall move. Native hull sweeps check landing support, monster clip and drops. An existing wall run can release separately. Check a free side, one wall, two obstacles and a glass landing. Academy must also compare each hilt restriction before committing the clip. Verify the rejected branch leaves the previous action intact.

**JK3MP** Academy MP 1969 evaluates its own movement commands and saber restrictions. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 1333/2279. OpenJK adds SFL_NO_CARTWHEELS, SFL_NO_WALL_FLIPS and SFL_NO_WALL_RUNS to the Academy release logic. JKX checks the converted flags in SaberBlockAt. Follow 33d883872 for release and a9c66a505 for native clearance.

### Jedi dodge

Mapped blocks `jedi.dodge.sp.1`.

**JK2SP, JK3SP** The disruptor trace can skip a dodging Jedi. JKX requires ground, a saber, a valid model trace and expired dodgeMoveUntil. Low hits request a jump. Other poses schedule recovery and speed. Compare knockback and an obstructed low jump. JKX can return success without checking JumpWithClearance acceptance. Both SP difficulty and Speed rolls in the NPC branch are commented out.

**JK2MP** Outcast MP g_weapon.c 444/604 calls w_force.c 4818 for a player. Check forceDodge, Sight, walker, weapon and hand state. The JKX Jedi-only cast cannot supply the MP player dodge. A valid Sight user may take a hit instead.

**JK3MP** Academy MP g_weapon.c 542/745/3038 calls w_force.c 5681. The similarly named NPC_AI_Jedi.c stub is not the active definition. Compare grounded Sight and the separate mode-two rules. No MP player admission before the hit was found.

SP 1151/2058. OpenJK retains the NPC skill exclusion. JKX 6438c2a8f resolves surface and joint location. Keep player Force eligibility separate from NPC motion.

### Jedi ambush-watch

Mapped blocks `jedi.ambush-watch.sp.1`, `jedi.ambush-watch.sp.2`.

**JK2SP, JK3SP** Event_PostSpawn records the original move type for flag 16 only after a cling starts. The waiting tick reclaims both channels. A visible crosshair target bypasses the normal range checks. Otherwise require PVS and a player below within 512 vertical and 384 horizontal units. Beyond 64 compare the cloaked 30 degree view with 45 uncloaked, including a blocked sight line.

**JK3MP** Academy MP 5413/5509 has independent client selection and noclip state. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 4557/6124 and 4635/6206. OpenJK retains both SP tests. JKX ebad55ba2 and 63e156b96 replace noclip with suspended native movement.

### Jedi ambush-drop

Mapped blocks `jedi.ambush-drop.sp.1`.

**JK2SP, JK3SP** An assigned opponent bypasses another awareness roll. ReleaseCeilingHold restores movement, then ThinkNPC requests BOTH_CEILING_DROP, ignition, decloak, anger and slow fall. Pain can release only a remaining cling channel. Check a preassigned enemy against a new danger alert, then pain with one channel already replaced. Academy exempts Boba and rocket troopers from saber activation. Verify those classes at their own dispatch.

**JK3MP** Academy MP 5495 clears the hold and starts the drop using server animation state. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 4624/6191, JKX 1065d211f. The drop is a caller sequence rather than a side effect of restoring physics.

### Jedi patrol

Mapped blocks `jedi.patrol.sp.1`, `jedi.patrol.sp.2`.

**JK2SP** An eligible PVS opponent within 220 units or an approaching lit throw inside 200 can bypass distant watching. The ceiling path separately checks danger after player detection fails. Compare the first 3000–5000 ms watch deadline with repeat investigation. Preserve Raven’s unusual same-team danger owner filter. Verify whether SetEnemy accepts that owner.

**JK3SP** Academy also admits NPCAI_NO_JEDI_DELAY with clear sight inside 1024 horizontal units and sets aggression to 20. JKX uses the ordinary staged watch sequence. A flagged opponent can wait or enter combat at aggression three instead. Check a distant visible player with and without the flag. Authored flag import must be verified before live qualification.

**JK3MP** Academy MP 5523/5394 selects clients and danger events in its own patrol loop. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 4649/6220 and 4537/6104. OpenJK keeps the SP danger ownership condition. JKX 78cf7d852 rates the opponent before resetting pressure. Shared alert storage does not decide the ambush.

### Jedi hilt-pursuit

Mapped blocks `jedi.hilt-pursuit.sp.1`.

**JK2SP** A settled saber can become a goal during follow or combat. The follower exception covers Shadow Trooper, Luke, Tavion and Desann. The actual return still rejects the broken-parry move. Check selection and physical recall independently during pain and a live parry timer. The JKX resolver consumes the blocked event earlier than Raven.

**JK3SP** Academy exempts Shadow Trooper, Alora and boss-flagged actors after the broken-parry check. JKX uses the Outcast slap list plus Shadow Trooper while following. An injured Alora or other boss can decline a grounded hilt. Compare Alora, ordinary Luke and an unnamed boss with identical pain deadlines and no broken parry.

**JK3MP** Academy MP 5678 has a separate pickup test in the follower path. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 4803/6383. OpenJK retains the changed class list. JKX 7fef6f9db controls selection, 2cbf28ba5 the slap predicate and 7d05a5d0b the eventual pull.

### Jedi follow

Mapped blocks `jedi.follow.sp.1`.

**JK2SP** A follower checks sight, fresh alerts and the leader’s opponent before rating a new enemy. A jump toward a guide or settled hilt remains a separate movement decision. Check alert identity and the 500–1000 ms response delay. Compare an already jumping follower with an obstructed route.

**JK3SP** Academy follows ordinary movement with a one-in-four self-heal attempt while hurt, unengaged, trained and not healing. No corresponding FollowHealDebouncer was found in the JKX companion loop. Check an injured idle follower. Success delays another attempt by 12–18 seconds and failure by 1–2 seconds. Ordinary combat Heal cannot substitute for this branch.

**JK3MP** Academy MP 5706 has a distinct server follower path and grounded saber checks. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 4830/6411. OpenJK retains the Academy follow-heal branch. JKX 3bb0030ce and 9406e94c9 separate perception and guide traversal.

### Jedi pain

Mapped blocks `jedi.pain.sp.1`, `jedi.pain.sp.2`.

**JK2SP, JK3SP** Pain gates protected actions before ReactToPainSource uses the attacker’s saber, resets parry timing and rolls style and aggression independently. Other weapons increase pressure. Grip release and animation admission follow. Compare zero damage, a gripped actor, a protected pose and a ceiling interruption. Check Academy Absorb and Protect decisions separately from the visible flinch.

**JK3MP** Academy MP 5306/207 writes the NPC defense deadline and selects pain on server state. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 4456/5968 and 200/205. OpenJK retains the Academy Force response branches. JKX 522ec2546 gates entry and 1e5fe885a handles title-specific class recognition.

### Jedi spawn

Mapped blocks `jedi.spawn.sp.1`, `jedi.spawn.sp.2`.

**JK2SP** Raven spawn wrappers choose a type before SP_NPC_spawner. JKX emits named definitions and initializes opening style, hilt and actor clocks at Spawn. Compare explicit types with absent types and conflicting Reborn flags. Conversion of a named profile alone cannot reproduce random fallback selection.

**JK3SP** Academy imports registered roles, resolves the authored class, then chooses a hilt by effective actor title. The roles include Luke, Tavion, Desann and Reborn variants but omit both Shadow Trooper defaults. Check a flag-four student, an explicit Reborn and an untyped Shadow Trooper separately. A fixed role list cannot establish the authored random choice.

**JK3MP** Academy MP g_spawn.c 556/591 registers Luke and Shadow Trooper. NPC_spawn.c uses its own profile selection and spawner. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP_NPC_Jedi 1893/2497. OpenJK replaces the Academy student sequence with bounded random selection. JKX 25fe07593 exports Outcast duelists. Academy 3f9abcee3 and b2dc1b57d resolve roles and definitions. Compare the roster before crediting NPC placement.

### Jedi shadow-assets

Mapped blocks `jedi.shadow-assets.sp.1`, `jedi.shadow-assets.sp.2`.

**JK2SP** Outcast exports both shadow variants. Event_PostSpawn resolves ammo_force and starts cloaking for a recognized class. Compare both converted variants and their death drop. Registration and actual pickup spawning are distinct.

**JK3SP** Academy Duelists emits cloak samples for saboteurs. Event_PostSpawn can resolve ammo_force for an actor of the right class but the Academy role list lacks the Shadow Trooper pair. A saboteur sound binding cannot establish a spawnable shadow model. Check both class aliases and their material and voice dependencies before qualifying an Academy drop.

**JK3MP** Academy MP 103 uses BG_FindItemForAmmo. NPC_spawn.c 3435 and 4018 call the precache. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP precache 79/94. OpenJK keeps these dependencies. JKX ebad55ba2 resolves the item and OnDeath owns release. Prior model preparation and the actual Raven precache have different boundaries.

### Jedi cloak

Mapped blocks `jedi.cloak.sp.1`, `jedi.cloak.sp.2`.

**JK2SP** An active or flying saber, death, Grip or live pain timer breaks cloak. SetCloaked ignores repeated requests and writes a 2000 ms transition on either edge. At exact pain expiry neither strict inequality changes state. Compare an already cloaked actor, a repeated call and a death interruption.

**JK3SP** Academy also checks the shadowtrooper type prefix and rejects active Drain. JKX only checks the class, uses the Outcast sound paths and tests Grip without the Drain exclusion. Under Drain a shadow actor could stay hidden or recloak early. Check a matching class with a different type, then Drain alone with an inactive blade. The Academy profile is still a dependency.

**JK3MP** Academy MP 799/835 toggles FL_NOTARGET, tests saberHolstered and leaves the Grip and Drain tests commented out. Do not copy the SP transition deadline to MP. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 145/174 and 556/585. OpenJK preserves the Academy Drain guard. JKX df8ef1b09 owns state and 63f8aa381 gates the transition.

### Jedi resistance-cue

Retained block `jedi.resistance-cue.sp.1`.

**JK2SP, JK3SP** An accepted resistance pose may reserve a voice slot even on the no-penalty path. The actor gate is strict and successful admission consumes 3000 ms even if the native channel is busy. Check equality, one millisecond after expiry and a missing pose. Compare the separate retail player branch before treating this NPC implementation as complete.

**JK3MP** Academy MP 137 is invoked from the throw resistance path at 269. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

Raven SP 111/151 unchanged in OpenJK. JKX 5e4f5aa36 combines playback with the resistance pose and motion penalty. The cue does not decide the physical counter.

### Jedi deflect-cue

Retained block `jedi.deflect-cue.sp.1`.

**JK2SP, JK3SP** Blade and thrown-saber contacts request a line. A living NPC past its speech deadline draws one of three deflect events and reserves 3000 ms. Compare simultaneous requests with an occupied voice channel. One reaction does not establish that every retail hit-owner path emits the cue.

SP 124/164, retained in OpenJK. JKX ef7bca9d1 centralizes the timer. Academy MP only defines the helper. Keep its lack of callers distinct from the resisted push and confusion callbacks.

### Jedi confusion-cue

Mapped blocks `jedi.confusion-cue.sp.1`.

**JK2SP** Raven Outcast chooses CONFUSE1 or CONFUSE2 for living actors. OpenJK changes Tavion and Desann to three confusion lines and chooses taunt or gloat for others. JKX follows that later selection before checking the voice channel. With fixed draws compare an ordinary Reborn and Desann. An ordinary actor now consumes a category draw and can deliver a taunt instead of confusion.

**JK3SP** Raven Academy and OpenJK add Alora to the confusion group. JKX recognizes Tavion and Desann only when the saber resistance path reaches ResistMindTrick. Alora can draw a taunt or gloat instead. Compare the cue and draw count with the no_mind_trick early return disabled and with a busy channel.

**JK3MP** Academy MP w_force.c 2681 calls the NPC helper at 163. Its named list omits Alora. No Academy MP NPC Jedi dispatch was established. Multiplayer bot actions cannot establish this NPC decision.

SP 137/177. JKX 79a157302 owns the line choice. PlayerForce.inl can divert a higher-level request into remote view first. Keep the intentional OpenJK Outcast baseline distinct from the Academy class omission.

## JKX reverse scope

### Reverse jedi-destroyer

**Commit the Cultist Destroyer to a terminal attack** · `jedi.destroyer`

Identification, closing the gap and the terminal special form one commitment. A generic Rage activation cannot establish that the actor explodes once.

- **JK2SP** · excluded · Outcast has no melee Destroyer profile.
- **JK2MP** · excluded · Arena bots have no Destroyer dispatch.
- **JK3SP** · applies · Select the authored cultist, commit at reach and finish the timed explosion. `game/AI_Jedi.cpp:Jedi_CultistDestroyer`, `game/AI_Jedi.cpp:Jedi_CombatDistance`, `game/AI_Jedi.cpp:Jedi_AttackDecide`, `game/AI_Jedi.cpp:Jedi_InSpecialMove`
- **JK3MP** · applies · The server NPC controller carries its own approach and terminal path. `game/NPC_AI_Jedi.c:Jedi_CultistDestroyer`, `game/NPC_AI_Jedi.c:Jedi_CombatDistance`, `game/NPC_AI_Jedi.c:Jedi_AttackDecide`, `game/NPC_AI_Jedi.c:Jedi_InSpecialMove`

JKX caller evidence in `reverseDiscovery` under `jedi.destroyer` covers `jk3sp`.

### Reverse jedi-kyle-grab

**Gate boss Kyle's grab attempt by actor state and opponent reach** · `jedi.kyle-grab`

Paired animation playback can persist without an autonomous attempt. Only the campaign caller chooses Kyle's grab from tactical range.

- **JK2SP** · excluded · No corresponding Kyle boss grab decision.
- **JK2MP** · excluded · No autonomous Kyle boss controller.
- **JK3SP** · applies · Check the boss and target before the close-range attempt. `game/AI_Jedi.cpp:Kyle_CanDoGrab`, `game/AI_Jedi.cpp:Kyle_TryGrab`, `game/AI_Jedi.cpp:Jedi_CombatDistance`
- **JK3MP** · excluded · Jedi_InSpecialMove recognizes paired Kyle poses but the server has no Kyle_CanDoGrab selection path.

JKX caller evidence in `reverseDiscovery` under `jedi.kyle-grab` covers `jk3sp`.

### Reverse jedi-power-arbitration

**Reserve a combat tick for a sustained power and release its attack delay** · `jedi.power-arbitration`

An existing hold can end the distance decision before a new ranged choice. The traced Academy code adds Drain and healing state to this arbitration.

- **JK2SP** · applies · Active Grip above rank one suppresses movement. Expiry clears gripping and writes attackDelay. `game/AI_Jedi.cpp:Jedi_CombatDistance`
- **JK2MP** · excluded · Bot commands do not run the NPC distance controller.
- **JK3SP** · applies · Reserve continuing Grip or Drain before selecting fresh actions and handle expiry independently. `game/AI_Jedi.cpp:Jedi_CombatDistance`
- **JK3MP** · applies · Server NPCs check both hold timers and expiry in their own order. `game/NPC_AI_Jedi.c:Jedi_CombatDistance`

JKX caller evidence in `reverseDiscovery` under `jedi.power-arbitration` covers `jk3sp`.

### Reverse jedi-power-choice

**Choose a new ranged Force attack against an eligible opponent** · `jedi.power-choice`

The availability and opponent tests precede requesting a hand power. Activation and resource accounting still belong to Force execution.

- **JK2SP** · applies · Consider the opponent's thrown saber and the opportunity for Grip or another available attack. `game/AI_Jedi.cpp:Jedi_CombatDistance`
- **JK2MP** · excluded · The arena bot command owner has its own power selection.
- **JK3SP** · applies · Include the additional Drain option and class-specific choices at distance. `game/AI_Jedi.cpp:Jedi_CombatDistance`
- **JK3MP** · applies · Compare NPC attack choices independently of bot power commands. `game/NPC_AI_Jedi.c:Jedi_CombatDistance`

JKX caller evidence in `reverseDiscovery` under `jedi.power-choice` covers `jk2sp`, `jk3sp`.

### Reverse jedi-pursuit-speech

**Reserve team and speaker cooldowns for a chase line** · `jedi.pursuit-speech`

A chase line can be suppressed despite successful pursuit. Its trigger differs from an idle taunt.

- **JK2SP** · applies · Gate the chase event during approach and pursuit. `game/AI_Jedi.cpp:Jedi_CombatDistance`, `game/AI_Jedi.cpp:Jedi_Hunt`
- **JK2MP** · excluded · Outcast bot chat has no Jedi chase voice timer.
- **JK3SP** · applies · Consider chase speech during approach under campaign speech restrictions. `game/AI_Jedi.cpp:Jedi_CombatDistance`, `game/AI_Jedi.cpp:Jedi_Hunt`
- **JK3MP** · applies · Server NPCs emit JCHASE events independently of player chat. `game/NPC_AI_Jedi.c:Jedi_CombatDistance`, `game/NPC_AI_Jedi.c:Jedi_Hunt`

JKX caller evidence in `reverseDiscovery` under `jedi.pursuit-speech` covers `jk2sp`, `jk3sp`.

### Reverse jedi-scepter-contact

**Resolve Tavion's autonomous Scepter contact during the held attack** · `jedi.scepter-contact`

The direct weapon beam has its own owner. The boss loop consumes the active hold and offhand state before applying repeated contact.

- **JK2SP** · excluded · Outcast Tavion lacks the Scepter.
- **JK2MP** · excluded · No Scepter boss owner.
- **JK3SP** · applies · While the hold is active trace the equipped Scepter until its stop window. `game/AI_Jedi.cpp:Tavion_ScepterDamage`, `game/AI_Jedi.cpp:Jedi_InSpecialMove`
- **JK3MP** · excluded · The Scepter hold and Tavion_ScepterDamage call in NPC_AI_Jedi.c are commented out.

JKX caller evidence in `reverseDiscovery` under `jedi.scepter-contact` covers `jk3sp`.

### Reverse jedi-special-phase

**Let committed special animations preempt ordinary duel decisions** · `jedi.special-phase`

Determine whether the special owns this tick separately from individual attack damage. Several MP pose checks survive even when the corresponding campaign attack cannot be initiated.

- **JK2SP** · excluded · Outcast has no Academy special-phase dispatch.
- **JK2MP** · excluded · No NPC duel phase owner.
- **JK3SP** · applies · Process active grabs, power holds and boss moves before ordinary tactics. `game/AI_Jedi.cpp:Jedi_InSpecialMove`, `game/AI_Jedi.cpp:NPC_BSJedi_Default`
- **JK3MP** · applies · Handle paired poses, Drain holds and active special cases before normal combat. `game/NPC_AI_Jedi.c:Jedi_InSpecialMove`, `game/NPC_AI_Jedi.c:NPC_BSJedi_Default`

JKX caller evidence in `reverseDiscovery` under `jedi.special-phase` covers `jk3sp`.

### Reverse jedi-support-jump

**Resolve jump-off and knockdown when landing on a grounded actor** · `jedi.support-jump`

The supporting actor can react even if the jumper's pose prevents a second jump. The JKX references cover only the traced Jedi callers.

- **JK2SP** · applies · Check the live support, rank, team and knockdown exceptions separately from the launch. `game/g_active.cpp:ClientThink_real`
- **JK2MP** · excluded · Arena forceKickFlip consumes a kicked victim through a different path.
- **JK3SP** · applies · Distinguish actor support from ordinary ground and handle the supporting actor's response. `game/g_active.cpp:ClientThink_real`
- **JK3MP** · excluded · Multiplayer kick contact does not use this campaign jump-off branch.

JKX caller evidence in `reverseDiscovery` under `jedi.support-jump` covers `jk2sp`, `jk3sp`.

### Reverse jedi-victory

**React to a defeated opponent with an eligible victory line** · `jedi.victory`

Killer attribution and the speech deadline govern the post-combat reaction independently of the damage event.

- **JK2SP** · applies · Resolve a victory event after defeating the enemy. `game/AI_Jedi.cpp:Jedi_Attack`
- **JK2MP** · excluded · Bot chat and match victory announcements have separate triggers.
- **JK3SP** · applies · Evaluate the defeated enemy and actor-specific response before returning to ordinary behavior. `game/AI_Jedi.cpp:Jedi_Attack`
- **JK3MP** · applies · The server NPC attack path retains its own victory events. `game/NPC_AI_Jedi.c:Jedi_Attack`

JKX caller evidence in `reverseDiscovery` under `jedi.victory` covers `jk2sp`, `jk3sp`.

## Retail-first discovery

### Retail first actors

Follow the behavior entry, movement request and actor-specific override. Separate unreachable functions, including Kothos_PowerRosh, from active linked combat.

- excluded · JK2SP × 1 · `DuelTraceEnabled`. DuelTraceEnabled is local diagnostic instrumentation, outside Raven gameplay.
- supporting `jedi.evade` · JK3SP × 4 · `Jedi_CheckEvadeSpecialAttacks`, `Jedi_CheckJumpEvasionSafety`, `Jedi_StartBackOff`, `NPC_EvasionSaber`. Select a response to incoming specials, reject unsafe jumps and request defensive separation.
- new `jedi.kata-choice` · JK3SP × 1 · `Jedi_CheckKataAttack`. Gate kata initiation separately from ordinary attacks.
- new `jedi.kick-choice` · JK3SP × 1 · `Jedi_DecideKick`. Evaluate a kick opportunity before requesting melee playback.
- supporting `jedi.special-phase` · JK3SP × 1 · `Jedi_InNoAIAnim`. Recognize animation locks which suspend routine tactics.
- new `jedi.rage-transition` · JK3SP × 2 · `Jedi_Rage`, `Jedi_RageStop`. Change Jedi combat disposition at rage entry and release.
- new `jedi.knockdown-resistance` · JK3SP × 1 · `Jedi_StopKnockdown`. Decide whether a Jedi avoids falling after an incoming impulse.
- excluded · JK3SP × 1 · `Kothos_PowerRosh`. Jedi_InSpecialMove comments out the only Kothos_PowerRosh call. No passive transfer is active.
- supporting `npc.specialist-kothos` · JK3SP × 5 · `NPC_Rosh_Dark_Precache`, `Rosh_TwinNearBy`, `Twins_DangerDist`. Support the linked healing decisions with twin presence, proximity and Rosh state checks.
- supporting `jedi.kyle-grab` · JK3SP × 1 · `Kyle_GrabEnemy`. Resolve Boss Kyle's grab request against a nearby victim.
- supporting `jedi.destroyer` · JK3SP × 1 · `NPC_CultistDestroyer_Precache`. Register the terminal Cultist attack assets.
- supporting `jedi.scepter-contact` · JK3SP × 1 · `NPC_TavionScepter_Precache`. Start the scepter beam or slam and evaluate the impact phase.
- new `jedi.scepter-slam` · JK3SP × 2 · `Tavion_ScepterSlam`, `Tavion_StartScepterSlam`. Start the slam and resolve its area attack independently from held beam contact.
- new `jedi.scepter-beam-start` · JK3SP × 1 · `Tavion_StartScepterBeam`. Prepare the beam warmup before the held contact window opens.
- new `jedi.sith-recharge` · JK3SP × 2 · `NPC_TavionSithSword_Precache`, `Tavion_SithSwordRecharge`. Prepare Sith sword effects and choose the autonomous recharge window.
- supporting `npc.jet-jump` · JK3SP × 1 · `RT_CheckJump`. Choose destinations for rocket trooper jet jumps.

## Retail-first scope review

### Scope jedi-kata-choice

**Choose a kata before a normal saber strike** · `jedi.kata-choice`

Jedi::ThinkNPC requests attacks separately from saber controller admission.

- **JK2SP** · excluded · Outcast Jedi_AttackDecide issues weapon input after saber checks. PM_SaberKataDone limits a chain and does not request an Academy kata special.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp Jedi_CheckKataAttack. Gate kata initiation separately from ordinary attacks. `game/AI_Jedi.cpp:Jedi_CheckKataAttack`
- **JK3MP** · excluded · NPC_AI_Jedi uses WeaponThink in Jedi_AttackDecide. PM_CanDoKata handles input in bg_saber, not an autonomous pre-strike kata choice.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

### Scope jedi-kick-choice

**Choose a contextual kick** · `jedi.kick-choice`

Jedi::ThinkNPC requests attacks, while kick eligibility precedes controller playback.

- **JK2SP** · excluded · Jedi_CombatDistance chooses advance, retreat and saber throw. Outcast lacks the Academy directional kick selection in this duel path.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp Jedi_DecideKick. Evaluate a kick opportunity before requesting melee playback. `game/AI_Jedi.cpp:Jedi_DecideKick`
- **JK3MP** · excluded · Server Jedi_AttackDecide has no contextual kick choice. PM_CheckAltKickAttack and PM_KickMoveForConditions are command consumers, not that decision.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

### Scope jedi-knockdown-resistance

**Intercept knockdown before entering recovery** · `jedi.knockdown-resistance`

Jedi::Pain classifies hits, apart from preventing the fall.

- **JK2SP** · excluded · G_Knockdown suppresses incompatible spin, flip and roll animations. No Jedi rank or levitation decision converts the impulse into an evasive recovery.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp Jedi_StopKnockdown. Decide whether a Jedi avoids falling after an incoming impulse. `game/AI_Jedi.cpp:Jedi_StopKnockdown`
- **JK3MP** · excluded · G_Knockdown uses BG_KnockDownable and a hand-extension timer. Boba_StopKnockdown is a distinct bounty-hunter helper without a Jedi interception caller.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

### Scope jedi-rage-transition

**Reset pressure and timers on Rage entry or exit** · `jedi.rage-transition`

UpdateJediForceJK3 handles powers separately from aggression changes.

- **JK2SP** · excluded · Outcast Jedi do not have Academy Rage or Tavion artifact loadouts.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · Jedi_Rage adjusts aggression and resets combat timers independently of Force cost. `game/AI_Jedi.cpp:Jedi_Rage`, `game/AI_Jedi.cpp:Jedi_RageStop`
- **JK3MP** · applies · Jedi_Rage adjusts aggression and resets combat timers independently of Force cost. `game/NPC_AI_Jedi.c:Jedi_Rage`, `game/NPC_AI_Jedi.c:Jedi_RageStop`

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors), [retail first actors](jkx-npc-source-inventory.md#retail-first-actors).

### Scope jedi-scepter-beam-start

**Warm up the Scepter beam** · `jedi.scepter-beam-start`

InSpecialMoveJK3 transitions into hold before sustained contact.

- **JK2SP** · excluded · Outcast Jedi do not have Academy Rage or Tavion artifact loadouts.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp Tavion_StartScepterBeam. Prepare the beam warmup before the held contact window opens. `game/AI_Jedi.cpp:Tavion_StartScepterBeam`
- **JK3MP** · excluded · SP_NPC_Tavion_New selects tavion_scepter, but d71d53e has no beam startup and the OpenJK Jedi_InSpecialMove SCEPTER_HOLD branch is commented out.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

### Scope jedi-scepter-slam

**Resolve the Scepter ground slam** · `jedi.scepter-slam`

InSpecialMoveJK3 gates ScepterDamageJK3 with the slam latch independently of beam contact.

- **JK2SP** · excluded · Outcast Jedi do not have Academy Rage or Tavion artifact loadouts.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp Tavion_ScepterSlam. Start the slam and resolve its area attack independently from held beam contact. `game/AI_Jedi.cpp:Tavion_ScepterSlam`, `game/AI_Jedi.cpp:Tavion_StartScepterSlam`
- **JK3MP** · excluded · The server spawner names the scepter variant, but d71d53e has no slam request and OpenJK comments out the SCEPTERGROUND damage branch.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

### Scope jedi-sith-recharge

**Recharge the Sith sword** · `jedi.sith-recharge`

TrySpecialJK3 is the equipment-specific gate, separate from ordinary Force choice.

- **JK2SP** · excluded · Outcast Jedi do not have Academy Rage or Tavion artifact loadouts.
- **JK2MP** · excluded · Outcast MP bots use StandardBotAI rather than the NPC behavior controller.
- **JK3SP** · applies · AI_Jedi.cpp NPC_TavionSithSword_Precache. Prepare Sith sword effects and choose the autonomous recharge window. `game/AI_Jedi.cpp:NPC_TavionSithSword_Precache`, `game/AI_Jedi.cpp:Tavion_SithSwordRecharge`
- **JK3MP** · excluded · SP_NPC_Tavion_New selects a Sith sword profile in d71d53e without an autonomous recharge window. OpenJK af116f2d adds healing during an existing SWORDPOWER pose, not the recharge decision.

Discovery evidence in [retail first actors](jkx-jedi-source-inventory.md#retail-first-actors).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation jedi-kata-choice

[Choose a kata before a normal saber strike](#scope-jedi-kata-choice)

- **JK3SP** · missing. AttackDecide never issues the rank, difficulty and input gated NPC kata request. The player command path in Saber.inl cannot supply the AI decision.

### Implementation jedi-kick-choice

[Choose a contextual kick](#scope-jedi-kick-choice)

- **JK3SP** · missing. Jedi combat considers weapon attacks and special grabs but lacks the enemy, recovery, rank and aggression gates that request a kick.

### Implementation jedi-knockdown-resistance

[Intercept knockdown before entering recovery](#scope-jedi-knockdown-resistance)

- **JK3SP** · missing. ReceiveForceThrow and knockdown recovery do not perform Jedi_StopKnockdown’s levitation and rank check before falling. BobaStopKnockdown belongs to another class.

### Implementation jedi-rage-transition

[Reset pressure and timers on Rage entry or exit](#scope-jedi-rage-transition)

- **JK3SP** · missing. UpdateJediForceJK3 can choose Rage and evasion reads the recovery window. Neither provides Jedi_Rage aggression and tactical timer changes on entry and release.
- **JK3MP** · missing. Jedi_Rage — AcademyBehavior requires JK3SP. No equivalent MP Jedi tactics callback resets pressure or timers on Rage entry and exit. Player Force state is separate.

### Implementation jedi-scepter-beam-start

[Warm up the Scepter beam](#scope-jedi-scepter-beam-start)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::TrySpecialJK3`. Combat calls TrySpecialJK3 with the offhand scepter and a distance gate. BOTH_SCEPTER_START leads into the held beam. The authored warmup emitter is not established. Bound through `jedi.scepter-beam-start.sp.candidate`.
  - Split structure, adapted call tree. Raven d71d53e and OpenJK start a bolted warmup, item sound and held clip together. CombatDistance calls TrySpecialJK3 with the offhand scepter at reach (50,256]. StartSpecialJK3 stops motion, uses the converted warmup sound and adds 200 ms before the held phase (aafb2c142). No warmup emitter or corresponding pain debounce is set here.
  - `Tavion_StartScepterBeam → TrySpecialJK3, StartSpecialJK3`

### Implementation jedi-scepter-slam

[Resolve the Scepter ground slam](#scope-jedi-scepter-slam)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::InSpecialMoveJK3`. Combat can request the ground slam. InSpecialMoveJK3 consumes scepterSlamDone once at 1200 ms remaining and invokes ScepterDamageJK3. Retail radius and victim filters need comparison. Bound through `jedi.scepter-slam.sp.candidate`.
  - Split structure, adapted call tree. CombatDistance chooses the close slam. ThinkNPC runs InSpecialMoveJK3 and latches one attack at 1200 ms remaining. ScepterDamageJK3 traces 128 units down and uses 300/150 radii (aafb2c142). Unlike d71d53e and OpenJK, it selects living damageable actors only, omitting 100-point breakable hits and explicit held-victim and no-knockback exclusions.
  - `Tavion_ScepterSlam → InSpecialMoveJK3, ScepterDamageJK3 / Tavion_StartScepterSlam → TrySpecialJK3, StartSpecialJK3`

### Implementation jedi-sith-recharge

[Recharge the Sith sword](#scope-jedi-sith-recharge)

- **JK3SP** · partial · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::TrySpecialJK3`. Combat tests sword charges, health, distance, aggression and deadline. Starting BOTH_TAVION_SWORDPOWER spends one charge and delays retry. Recharge bolt effects remain unconfirmed. Bound through `jedi.sith-recharge.sp.candidate`.
  - Split structure, different call tree. Duelists converts the recharge sample. CombatDistance reaches TrySpecialJK3 for a distant enemy, spends a charge and sets immunity through phase end +10 s and retry +20–30 s. AdjustHealthByDamage reads the deadline (aafb2c142). Raven d71d53e and OpenJK also allow a low-health idle retry, clear FL_UNDYING and bind recharge and invincibility effects, absent in this path.
  - `NPC_TavionSithSword_Precache → Duelists / Tavion_SithSwordRecharge → TrySpecialJK3, StartSpecialJK3, jkxJedi::AdjustHealthByDamage`

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review jedi-destroyer

- **JK3SP** · Commit the Cultist Destroyer to a terminal attack · implemented · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::DestroyerAttackJK3`. ThinkNPC sends an equipped Destroyer into continuous Rage, chases outside commitment range and disables damage on the Rage clip. InSpecialMoveJK3 resolves its guarded terminal event once at expiry. Bound through `jedi.destroyer.sp.inline`. [Prior evidence](#reverse-jedi-destroyer)
  - JK3SP · mixed · adapted. ThinkNPC dispatches a Destroyer before ordinary dueling. DestroyerAttackJK3 starts Rage, approaches and disables damage on commitment. InSpecialMoveJK3 delegates the guarded terminal event to DestroyerFinishJK3.
  - `Jedi_CultistDestroyer → CultistDestroyer / Jedi_CombatDistance → DestroyerAttackJK3 / Jedi_AttackDecide → DestroyerAttackJK3 / Jedi_InSpecialMove → InSpecialMoveJK3, DestroyerFinishJK3`
- **JK3MP** · missing. Raven d71d53e has no Jedi_CultistDestroyer. OpenJK af116f2d adds the MP dispatch and committed attack through Jedi_InSpecialMove to WP_Explode. JKX gates the specialist on JK3SP (8ac43df1b) and rejects combat spawns in MP (6521766f1). [Prior evidence](#reverse-jedi-destroyer)

### Review jedi-kyle-grab

- **JK3SP** · Gate boss Kyle's grab attempt by actor state and opponent reach · implemented · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::TrySpecialJK3`. CombatDistance calls TrySpecialJK3 (105c97c93) for grounded boss Kyle, gating grab by reach, opponent eligibility, attack deadline and chance. InSpecialMoveJK3 checks hand contact again before pairing. Bound through `jedi.kyle-grab.sp.inline`. [Prior evidence](#reverse-jedi-kyle-grab)
  - JK3SP · direct · adapted. CombatDistance checks taunt and Grip before TrySpecialJK3. Ground, reach, deadline and chance gate the attempt. KyleCanDoGrab checks the victim again at hand contact.
  - `Kyle_CanDoGrab → KyleCanDoGrab / Kyle_TryGrab → TrySpecialJK3 / Jedi_CombatDistance → CombatDistance`

### Review jedi-power-arbitration

- **JK2SP** · Reserve a combat tick for a sustained power and release its attack delay · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::CombatDistance` · `jedi.power-arbitration.sp.review1`. Combat checks HoldingStrongGrip before pursuit and again before attacking. CombatDistance clears an interrupted gripping timer and assigns up to 1000 ms recovery. Full suppression of intervening movement remains unconfirmed. [Prior evidence](#reverse-jedi-power-arbitration)
- **JK3SP** · Reserve a combat tick for a sustained power and release its attack delay · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::CombatDistance` · `jedi.power-arbitration.sp.review1`. Combat suppresses saber requests during Drain and active casting. CombatDistance releases the Grip timer into attackDelay but an independent equivalent Drain expiry is unconfirmed. [Prior evidence](#reverse-jedi-power-arbitration)
- **JK3MP** · missing. Raven Jedi_Combat invokes Jedi_CombatDistance before Jedi_AttackDecide, including active Drain and draining timer handling. MP bot UseForce chooses player commands instead. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-jedi-power-arbitration)

### Review jedi-power-choice

- **JK2SP** · Choose a new ranged Force attack against an eligible opponent · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::TryForcePower` · `jedi.power-choice.sp.review1`. CombatDistance calls TryForcePower to filter script, stagger, flight and range before selecting a Force request. Coverage of the thrown enemy saber opportunity remains incomplete. [Prior evidence](#reverse-jedi-power-choice)
- **JK3SP** · Choose a new ranged Force attack against an eligible opponent · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::TryForcePower` · `jedi.power-choice.sp.review1`. TryForcePower runs JediForceJK3 before its Outcast fallback (f7ed76bd2), adding Academy hand powers and Drain. All rank-dependent alternatives and random draw order remain unconfirmed. [Prior evidence](#reverse-jedi-power-choice)
- **JK3MP** · missing. Raven Jedi_Combat invokes Jedi_CombatDistance before Jedi_AttackDecide, including active Drain and draining timer handling. MP bot UseForce chooses player commands instead. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-jedi-power-choice)

### Review jedi-pursuit-speech

- **JK2SP** · Reserve team and speaker cooldowns for a chase line · implemented · `src/game/jkx/ai/Jedi.cpp:jkxJedi::PursuitSpeech` · `jedi.pursuit-speech.sp.review1`. Approach and hunting call PursuitSpeech. An accepted event reserves both voice_next and the team world deadline for 3000 ms, choosing a chase or lost cue. [Prior evidence](#reverse-jedi-pursuit-speech)
- **JK3SP** · Reserve team and speaker cooldowns for a chase line · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::PursuitSpeech` · `jedi.pursuit-speech.sp.review1`. Approach and hunting reserve the same three-second team and speaker cooldowns through the Outcast JediPursuitSpeech selector. Academy-specific event eligibility remains unverified. [Prior evidence](#reverse-jedi-pursuit-speech)
- **JK3MP** · missing. Jedi_CombatDistance emits EV_JCHASE variants during pursuit. Bot personality chat does not execute this NPC voice decision. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-jedi-pursuit-speech)

### Review jedi-scepter-contact

- **JK3SP** · Resolve Tavion's autonomous Scepter contact during the held attack · partial · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::ScepterDamageJK3`. InSpecialMoveJK3 schedules ScepterDamageJK3 on active hold frames from the offhand flash socket. The native trace and behavior cadence do not establish all retail sampling and hit windows. Bound through `jedi.scepter-contact.sp.inline`. [Prior evidence](#reverse-jedi-scepter-contact)
  - JK3SP · direct · adapted. InSpecialMoveJK3 dispatches slam and hold separately. ScepterDamageJK3 samples the offhand flash using a native trace. Full timing equivalence remains unverified.
  - `Tavion_ScepterDamage → ScepterDamageJK3 / Jedi_InSpecialMove → InSpecialMoveJK3`

### Review jedi-special-phase

- **JK3SP** · Let committed special animations preempt ordinary duel decisions · partial · `src/game/jkx/jk3sp/ai/JediSpecial.inl:jkxJedi::InSpecialMoveJK3`. ThinkNPC checks InSpecialMoveJK3 before ordinary dueling, holding committed grabs, Scepter phases and Destroyer attacks. This registry does not establish every authored special-animation branch. Bound through `jedi.special-phase.sp.inline`. [Prior evidence](#reverse-jedi-special-phase)
  - JK3SP · direct · adapted. ThinkNPC tests an existing special before tactical arbitration. InSpecialMoveJK3 holds the active phase or releases interrupted ownership. Other retail special animations remain outside the verified subset.
  - `Jedi_InSpecialMove → InSpecialMoveJK3 / NPC_BSJedi_Default → ThinkNPC`
- **JK3MP** · missing. OpenJK af116f2d adds the early Jedi_InSpecialMove return to NPC_BSJedi_Default absent from d71d53e, including paired Kyle poses and Drain holds. JKX has no such server NPC entry after the MP spawner veto (6521766f1). [Prior evidence](#reverse-jedi-special-phase)

### Review jedi-support-jump

- **JK2SP, JK3SP** · Resolve jump-off and knockdown when landing on a grounded actor · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::JumpOffGroundActor` · `jedi.support-jump.sp.review1`. ThinkNPC calls JumpOffGroundActor on a live grounded support, checks vehicle and roll exclusions and requests launch. Pain and rank/team knockdown handling only continues for another jkxJedi. [Prior evidence](#reverse-jedi-support-jump)

### Review jedi-victory

- **JK2SP** · React to a defeated opponent with an eligible victory line · implemented · `src/game/jkx/ai/Jedi.cpp:jkxJedi::VictorySpeech` · `jedi.victory.sp.review1`. ThinkNPC calls VictorySpeech while gloating without a flying saber. Speech availability, silence and voice cooldown gate the numbered victory line and three-second reservation. [Prior evidence](#reverse-jedi-victory)
- **JK3SP** · React to a defeated opponent with an eligible victory line · partial · `src/game/jkx/ai/Jedi.cpp:jkxJedi::VictorySpeech` · `jedi.victory.sp.review1`. Gloating requests a numbered victory line with speech gates and team cooldown. Academy class-specific eligibility for both Jedi_Attack victory branches remains unconfirmed. [Prior evidence](#reverse-jedi-victory)
- **JK3MP** · missing. NPC_BSJedi_Default delegates to Jedi_Attack for post-kill speech. Match victory announcements do not inspect an NPC's defeated enemy. JKX rejects MP in jkxCinematicSpawner::Event_Activate before combat_spawn (6521766f1), with no separate server NPC dispatch. [Prior evidence](#reverse-jedi-victory)
### F6 Jedi Rage

Academy AI_Jedi.cpp at 704, 718, 1647 and 1959 separates intent, active Rage and discontinuation. Combat distance and Force selection can change aggression even if the power cannot start. Timed exit and enemy loss use the existing actor deadlines. See [F6](jkx-force-source-inventory.md#f6-enhancements).

### F7 resistance response

The NPC owns the response so an armed Academy Reborn without a saber can use it too. Academy includes Alora in the named confusion group. Ordinary Outcast opponents retain OpenJK taunt and gloat selection instead of requesting the original absent confusion clips. This supersedes the earlier Alora finding. Test a busy voice channel and an immune target separately.

### F8 channel release

Both titles check the actual torso before ending Grip. Academy meditation clears saber movement at entry and exit. Close Drain and eligible Rage and Absorb starts interrupt the active controller. Check an interrupted Jedi cast against a displaced pain animation in F9. See [F8](jkx-force-source-inventory.md#f8-presentation).

### F9 resistance

Resolve Grip jump and class rejection at acquisition. Stationary resistance and Lightning parry have independent presentation deadlines. See [F9](jkx-force-source-inventory.md#f9-persistence-and-defense).

### S2 equipped Jedi styles

Academy Jedi resolve hilt restrictions on spawn, restore, pickup and style change. Knowledge survives replacement while the active definitions supply the current vetoes. A scepter retains the paired style. Controlled gestures use equipped hilt clips. Autonomous tactical selection remains the Jedi controller's responsibility. [S2](jkx-saber-source-inventory.md#s2-stance-and-style-restrictions) records the pending controlled actor checks.

## J0 control and initialization

JK2SP 85f5846 and JK3SP d71d53e `NPC_Begin` honor entity health before profile defaults. Reborn, Jedi and Shadow Trooper classes bypass skill scaling. Only after these exclusions does Academy round the five named boss variants up from 75%, 100% or 125% of profile health. Tavion's scepter profile is Reborn. The Sith sword profile follows the boss rule. Preserve the Outcast declaration's explicit increment. `WP_SaberInitBladeData` distinguishes the player-copy class (Kyle versus player), Academy authored styles and rank fallback. Academy Reborn Masters share the Shadow Trooper class but lack its type prefix for cloak. Compare `jkxJedi::Spawn`, `Event_PostSpawn` and `CheckCloak` with the two NPC_spawn.cpp, wp_saber.cpp and AI_Jedi.cpp paths.

The two SP `NPC_RunBehavior` paths return on BS_CINEMATIC before autonomous Jedi behavior. At the native Think boundary, recheck ownership after SDK movement, release the half-gravity override before an early special return and keep saber locks, blade state and Force maintenance separate from attack replay. The pending J9 regression takes an opponent into scripted control, switches off the blade and returns to follow/default. Check no new attack during the shot, then renewed decisions and unchanged gravity after overlapping slow fall. Check Reborn 175 at every skill, Sith sword 188/250/313 and scepter 400 at every skill.

JK2MP has no corresponding autonomous Jedi NPC loop. Academy MP `NPC.c` halves the server behavior interval on hard for a saber user above lieutenant junior grade. This is a weapon test, independent of the selected specialist set. The goal-only arena Jedi dispatch from 597ea628f still needs pursuit and combat requests. J9 must compare armed, disarmed and scripted server decisions against remote observers. The J0 Release build and fresh clangd checks cover compilation only.

## J0 duelist spawners

The Raven spawners in NPC_spawn (Outcast 85f5846 and Academy d71d53e)
resolve class overrides before actor creation. Luke, Tavion and Desann
replace NPC_type. Reborn and ShadowTrooper retain explicit types. Reborn
tests Force user, fencer, acrobat and boss flags in that order. Draw zero
selects the second generic Jedi but the first shadow trooper. Campaign
runners retain cast overrides. Academy arena actors use server selection.
JK2MP has no corresponding autonomous actor path.

Academy shipped the three legacy Reborn profiles without their named skins.
G_SetG2PlayerModel retains the model materials when skin registration fails.
The imported profiles share the matching default forc_* materials when
no override exists. Native BSP cases cover conflicting flags, explicit
types, title-specific Tavion profiles and JK2MP exclusion. The Vulkan
export produced 53 Jedi profiles with 25 distinct bindings. This checks
asset availability. J9 still needs live actor, equipment and contact checks.

Open dependencies include the Academy random trainee flag (Q3Academy
character bindings, check all twelve modular combinations and SP player
family exclusion) and the original Outcast Jedi and trainer assets
(ExportJK2Duelist, verify meshes, skins and gaits). Outcast scripted and
repeated spawns need campaign runner callback and count coverage before
they can use the simple single-spawn path.

## J1 aggression and disengagement

The JK2SP 85f5846 and JK3SP d71d53e AI_Jedi decisions agree with the
Academy server in NPC_AI_Jedi.c on allegiance, Desann limits and initial
enemy rating. Friendly limits win before the class exception. At exactly
256 units the blaster contribution falls from eight to two and the
health contribution reverses. Replacement enemies restart chatter without
repeating first-contact ignition. JK2MP has no autonomous Jedi path.

The SP controllers and Academy server share roam renewal and saber shutdown
thresholds. A deadline still holds at equality. Shutdown can occur between
renewals. Academy SP alone adds pistol and concussion pressure and gives
the Destroyer five aggression points without a roam draw. Academy rejects
Rancor, Wampa and Sand Creature taunts after the chance draw and gives
Dark Rosh an 8–20 second cooldown. Ordinary speakers retain 5–10 seconds.
The original JK2SP parry path assumes a client enemy. Academy and maintained
OpenJK guard that access. JKX follows the guarded decision and preserves
the independent aggression and style draws.

The Release combat fixture passed the rating, class, weapon, speech and
clash cases. Fresh clangd checks covered the SP and server callers. J9
owns live patrol, follow, takeover, target replacement and remote ignition.
Server combat timer and taunt qualification needs J5 failed attack and
hilt return, J6 Rage and J9 numbered voice aliases in Q3ArenaNPC. Check
that idle taunts only run after legal attack refusal, and that victory
erosion spends three points after return. Recheck authored timer resets
against a fresh actor. No client prediction or multiplayer wire changes.

## J1 saber timers

NPC_SetMiscDefaultData calls Jedi_ClearTimers after saber setup. The
Outcast campaign gates the call by team and class. Academy SP uses the
equipped hilt and the MP server checks the current weapon after loadout.
The shared operation resets 21 deadlines at the current tick. Both Academy
paths add Grip and Drain. Only Academy SP adds special evasion. An explicit
deadline is still active at equality. JK2MP has no corresponding NPC path.

The fixture supplies stale deadlines, checks all four variant write counts
and verifies the first permitted roam draw one tick after initialization.
J5 and J6 own the remaining MP combat pressure and event checks once
server hilt reach, accepted attacks and Rage are available. J9 should
compare a fresh actor, a delayed spawn and a mid-combat reload.

## J2 Prediction and pursuit

Raven 85f5846 and d71d53e, checked against OpenJK. Trace JKX 737bdccd1, f92fd58fd, 7df69b1fc, a95264686, 10b284b1d, 2a73309c6 and the J1 lifecycle in d7cb342b2. JK2MP players and bots have no autonomous Jedi path here.

- Both campaigns and Academy server lead actors by three 100 ms decisions. Brush targets use the lower face in native coordinates. SP Outcast retains its blade length. Academy SP takes the longest equipped blade and gates striking on relative movement and yaw. A rejected second hilt with stale dimensions is outside the equipped model. MP uses primary blade zero. Native collision owns clearance.
- Academy AI_Jedi.cpp 4580, 5361, 5756 and 5815 separate head aim, opponent motion and pursuit. Preserve heading for lateral kicks where both released code and OpenJK leave angles unassigned. Check rear kicks and thrown pitch separately. A position goal needs the strict 40 unit test. The disabled SP chase jump stays disabled. Outcast retains its fallback. Sight through breakables and approach speech use the campaign sight owner. Both SP releases and codemp check the 384 threshold before chance. Lost speech requires occlusion, chase silence still spends the cooldown.
- NPC_spawn passes nodelay by presence. After immediate threats, clear LOS and horizontal distance below 1024 select aggression 20. Check a key with value zero and a vertically displaced enemy. Academy follower Heal spends its long retry even if activation fails. Broken parry precedes pickup pain exceptions. Ordinary attacks return early during pain.
- codemp NPC_AI_Jedi.c 1200-1320, 1413-1855, 3711-3819, 4667-4819, 5110-5229, 5523-5660 and 6151-6164 feed server pursuit, jump retries, patrol and replacement. Retain the slot-zero watch. Four arena definitions cover single, dual, staff and cultist. The server AI owns decisions and Q4 supplies route execution. No new network fields.
- J3 owns jump landing safety and final enemy-motion cancellation. J5-J7 own pose, grip, attack timing, spinning and thrown hilt inputs. J9 must check follower routing, ambush danger, incoming hilt, early look-only watch, team speech and remote delivery against matched server and client. Compare pursuit before and after losing sight, blocked stairs and target swaps. These checks remain open.

J2 batch evidence. LLVM 23.1.7 Release, fresh diagnostics for Jedi, NPC, CinematicSpawner, Q3Convert and Q3Map without errors. Combat policy and RBSP executables passed, including 56 new compile-time assertions. The native Vulkan arena export published 895 files. All four new definitions resolve their hilt declarations and all 36 detected, chase and lost samples exist. Staged game module SHA-256 ACB87D246AFDBB2DE8883EBAA6CB86AD5138B88D58956A6667A649D16165D068 matched the linked build. No live match claim.

## J3 Strafing retreat and jump safety

Raven JK2SP 85f5846 AI_Jedi.cpp 400, 1061, 3009, 3140, 3568 and 4429. Academy d71d53e AI_Jedi.cpp 848, 1095, 1964, 4670, 4849, 5339 and 5938. Compare codemp NPC_AI_Jedi.c 1079-1195, 1876-1926, 3824-4010, 4074-4092 and 4889-5292. OpenJK retains the reciprocal target and rank gates. JK2MP has no autonomous consumer. JKX history aeffa5110, 597ea628f and 4fd6ec9d7 separates command construction from native steering.

- Share the two axis holds, neutral pause on a reversal and raw yaw test. Academy SP alone tracks four last-direction deadlines. Combat steering applies the command before the reciprocal flip, wall or backstab response. An opponent must actually target this duelist. Ordinary MP human aiming does not supply an AI enemy link. Server walking limits each byte before gait scaling.
- A half-command hull sweep tests walls before a floor probe. The converted bot clip is aassolid, distinct from monsterclip. Retain the actor mask for support, handle a starting overlap, reject walls and reverse a drop before considering a route. The initial side probe does not consume the opposite choice. Verify a blocked retreat with an open alternate direction and a lower goal.
- Compare bg_pangles.cpp 88 and 446. Academy accepts shallow wall slopes and interrupts at the tangent obstruction. Outcast requires a vertical wall. Jedi_CheckJumps samples ordinary launch segments and tests support below the first obstruction. Explicit chase arcs have a different owner. J4 supplies the MP evasion command and J5 the jump attack, pose and lock-winner producers. Do not count the server jump guard as exercised by chase.
- ClientThink_real in g_active.cpp 2215 and 5042 diverges on live actor support. Outcast launches. Academy avoids a second leap near a ledge, nudges only a stationary levitator and keeps tangential velocity for 100 ms through idPhysics_Monster::Evaluate. Resolve forced knockdown before normal Desann and rank rules. Crush pain precedes the supporting actor's pose. J9 must observe player and NPC support, possessed victims, creature-specific reactions, mid-slide restore, wall release and remote movement.
- LLVM 23.1.7 Release and the combat-policy executable passed with 49 new compile-time assertions. Fresh diagnostics covered Jedi, NPC, NPC_Weapon, Physics_Monster and the fixture translation unit. Staged and linked DLL SHA-256 393CE57A176E842D8BE97FF33B8D6A6944007BC128B2A5FA01F9F2D88F61294D. Live Vulkan checks are batched at J9.

## J4 threats parries and dodges

Raven 85f5846 and d71d53e, checked against OpenJK. Compare AI_Jedi.cpp at
1151, 1574, 1712, 2328 and 2552 (Outcast) and 1067, 2058, 2565, 2724,
3593, 3780 and 4043 (Academy) with codemp NPC_AI_Jedi.c 1969-3614,
w_saber.c 5436 and 9282 and the active w_force.c rifle response in each MP game.
The commented NPC dodge body is not the multiplayer player consumer.

- Both campaigns and Academy arena NPCs project blade motion against the defender
  axis with native body traces. Campaign Academy selects the nearest observed
  blade and resets motion across blade changes. Arena code retains the primary
  blade check. Missing or discontinuous samples cannot establish a swing.
- Campaign guards distinguish quick reactions from permission to cancel busy
  moves. The active special predicate replaces SpecialOnlySaberPose (207c12aa4687)
  and SpecialAttackPose (5fcbc9b2817c). Check Rage, Drain interruption, special
  spins and roll-stab responses separately from ordinary parry recalculation.
- Academy server decisions separate dodge time, defense debounce, recalc and hold.
  Missile anticipation shares the player scan. Actual body and bolt contacts
  recheck facing, guard and cooldown. A body parry alone cannot start a blade lock.
  MP style input here is the NPC_stats field capped at five. J7 owns actual
  multi-hilt style selection.
- In both arenas the disruptor checks grounded Sight or Speed before parry.
  The J4 change to F6/F7 adds active saber and lock deadlines to weapon time.
  Outcast MP has no corresponding autonomous Jedi loop.

Release and deterministic evidence. The combat policy and native RBSP fixtures
passed. The arena converter published 895 files. All three specialist job tests
passed, including ranks for Boba, the cultist and three Reborn profiles. The
staged DLL matched the linked module at
77F7F7A42B826AE3CD884C960184314EE2324B28D67A0B78FA0514040138C2FB.
No map qualification is claimed here.

Pending checks. J5 must supply arena NPC attack samples for reciprocal defenses
and broken guards. J6 must verify Force push, cancellation and costs. J7 must
check thrown interception and J8 Boba reactions. Arena movement still needs a
sustained wall tangent, release and reversal test. Presentation owns the MP
speed-burst skin. Outcast's AT-ST cheat is outside ordinary match qualification.
J9 must observe near misses, failed parries, difficulty, save continuity, actual
damage suppression, remote recovery and absence of duplicate feedback on Vulkan.

## J5 attack requests and contact

**Source review.** Compare 85f5846 and d71d53e campaign AI_Jedi.cpp
(Jedi_AttackDecide, Jedi_AdjustSaberAnimLevel and Jedi_CombatTimersUpdate),
Academy Jedi_DecideKick, Jedi_CheckKataAttack and Jedi_Attack, and codemp
NPC_AI_Jedi.c 1327-1410, 1481-1528, 4012-4413, 5114, 5255 and 6040-6082.
The active MP path runs NPC_combat.c ShootThink and WeaponThink before
bg_saber.c 3262-3358 and w_saber.c CheckSaberDamage. The maintained OpenJK
trees retain the distinction between an attack request and the accepted move.
Outcast MP has no corresponding autonomous Jedi NPC loop. Its players and
bots retain their existing command and saber decisions.

**Decision owners.** The two campaigns and Academy arena share parry and
broken-guard responses from JediEvents.h. Advancing on a knockaway consumes
no ordinary parry rolls. The arena preserves the confirmed guard quadrant
across deadline expiry and keeps a hit pending until weapon recovery. A hit,
a parry and a deflected bolt have separate consequences. Server chatter
uses the instance and team clocks and the converted Jedi voice bank.

Academy campaign kick selection now shares the player target scan. Queued
kicks wait for a ready move. Kata eligibility and the hilt override precede
ordinary attack playback. Outcast keeps its own lock pressure rule. In the
arena, airborne steering, style debounce, idle gesture, guarding and recovery
feed a single server controller. Server damage samples the authored hand
and hilt sockets. Clients derive hilt and blade presentation from their own
poses and receive ignition changes through native entity events, including
on entering visibility. Snapshot fields and campaign save layouts are unchanged.

**Batch evidence.** LLVM 23.1.7 Release, fresh warm resolver diagnostics,
native combat policy and RBSP fixtures passed. Specialist job checks verified
five profile records and nine additional cues each for four saber profiles.
The native arena job staged 931 files. The staged socket check found all six blade joints across five equipped hilts and four actor rigs. Linked and staged DLL SHA-256 was
EDB8D34BCCD64CC8A259AF6ED2CBA656E32536741BE7C7102C919A6FF601A05B.

**Open checks.** J6 owns Drain versus close kicks, interruption and Force
resource gates. J7 owns stance-specific chains, paired arena NPC locks,
thrown hilt interception and flight. J9 must check guard and wound ordering
against a human and another NPC, animated hilt alignment, taunt interruption,
remote impacts, visibility re-entry, save continuity and JK2 regressions.
Current NPC guards use body contacts. A lock-won condition alone does not
prove that an NPC pair can enter or win a lock. No live result is claimed.

## J6 Force and saber arbitration

**Decision trace.** Compared Raven 85f5846 and d71d53e with OpenJK
260c59c2 and JKX 4fd6ec9d7, 81526c658 and 8441dbd94. Both campaigns
run Jedi_CombatDistance before selecting an attack. A strong Grip keeps the
turn. An interrupted timer draws a recovery delay. Academy checks Drain
separately after Grip, including the case where both timers survived.
Its close Drain opportunity precedes a kick or a defensive push. Active
back-off still owns movement when a Grip rush would otherwise win.

**Choice and fallback.** The rank scale and ranged opportunity are shared
by both campaigns and Academy arena NPCs. Outcast checks reserve at selection
and checks the actual power on use. Academy SP checks knowledge and
restrictions earlier, has boss and Yoda draws, and spends only one
long-range opportunity on Tavion's sword recharge. A failed request can
still consume the opportunity. Academy MP leaves mid-range Drain disabled
and can request close Drain at 20 even though activation requires 25.
The server applies queued actions after evasion. JK2MP player and bot
commands have no autonomous Jedi_CombatDistance caller.

**Activation and resistance.** NPC_ParseParms supplies arena ranks. The
server owns timed channels, energy, movement and damage. Incoming casts
use the player receiver for counters, absorption, lift and energy. Grip
tracks a spawn identity and drops through cover even at rank three.
Only the server needs the caster reference. No new snapshot or save
fields. Both Academy paths change aggression and clear timers before the
Rage start gate. Only SP calls Jedi_RageStop on power removal. In both
pinned and current codemp the sole call to WP_ResistForcePush sits inside
the uncalled Boba_StopKnockdown. The MP push-failure cue is inactive.
SP BindVoiceProfile resolves pushfail where present. Keep the Academy
cue partial until the profile and three-second debounce are heard on
a resisted enemy push. Jedi_StopKnockdown selects the escape direction,
resets pain and dispatches the actor jump cue.

**Batch checks.** LLVM 23.1.7 Release and fresh resolver diagnostics passed
for the affected translation units. Combat policy and RBSP fixtures passed.
The native arena job staged 931 files and all five specialist job checks
passed, including thirteen power ranks per profile on five actors and
sixteen gesture bindings across four equipped rigs. Linked
and staged DLL SHA-256 matched at
C3A5439B9C7E88C21FCB93177D8FDF95E1571059E6ECF3BC39C3E57C2F82244E.

**Pending.** J7 owns arena NPC saber flight and lock entry. Check that the
alternate request starts a throw and that a locked defender can push.
J8 owns named overrides and gloat recovery. Check Heal after target death.
J9 owns live Vulkan checks for SP draw order and interrupted casts, MP
Grip release on removal, hit feedback, remote gestures, resource recovery
and Outcast regressions. Arena NPC pushes use the chosen enemy. Multi-target
throws and environmental credit need the MP Force and hazard owners to
check a second target and a lethal ledge. No live result is claimed here.

## J7 Cultists, Reborn and style specialization

Raven d71d53e8 SP NPC_spawn and AI_Jedi give a melee Destroyer its own approach and terminal Rage. The stock MP spawner selects cultist instead. OpenJK af116f2d adds explosive MP behavior. Keep the latter gap visible and verify the spawner identity before testing an arena terminal event. Campaign Reborn masters share the Shadowtrooper class without inheriting the name-based ammo drop. Bladeless Reborn use stealth acquisition. The campaign explosion references force/destruction_exp, absent from the installed archives.

SP bg_pmove and wp_saber require valid enemies for paired cuts within 150 units. MP bg_saber uses a 100-unit box trace that can hit allies. MP g_active corrects the profile style after loading the hilts. Only the thrown primary leaves the hand. The other hilt keeps its blade history. The NPC server sends flight changes and refreshes the pose on re-entry. Player snapshots retain their existing layout. Both MP titles use the shared thrown contact checks. Only Academy admits arena NPCs as client victims. JK2MP has no corresponding autonomous Jedi path.

The converter keeps role decisions separate from identical model, rig and voice exports. CG_HandleAppendedSkin returns zero for missing custom skins and tr_ghoul2 selects the embedded surface shaders. For the three absent legacy Reborn skins the arena and campaign converters now share ResolveRebornSkin. The shipped GLM has empty shader strings with truncated names behind the NUL. The existing campaign mapping uses model_default for the corresponding forc_* materials. This is a conversion adaptation, not a claim of renderer equivalence. Validate actual model bindings and missing bank diagnostics independently of team, Force and equipment decisions.

J9 owns live checks for independent hits, throw return, guard and late join. The saber controller still needs NPC lock admission, paired pressure and release before the two-sided lock check. The arena equipment owner needs a recoverable dropped hilt before testing pain and broken-parry pursuit. Check NPC hit cues and severing independently. The converter owns modular random Jedi selection. Check the resulting head, torso and lower parts on both sides.

Release and fresh LLVM 23.1.7 diagnostics passed. The native combat policy and RBSP fixtures passed. The Vulkan converter published 58 arena profiles including 16 saber Cultists, five other Cultists and 14 Reborn. All seven specialist staging tests passed, including campaign and arena declarations, gestures and hilt sockets. Three absent skins use the existing campaign rule. Rebornboss requests the missing reborn3 Jedi bank, so the exporter warns and leaves its Jedi cues unbound. Verify those cues only with a supplied bank. The staged game DLL matches the linked module (SHA-256 0A97341119B63E2D531615748CE4267D6FD7D9F6EB043E228B1B569F534EFE45). No live combat credit in this batch.

## J8 Named duelists and linked combat

Raven d71d53e8 and OpenJK code/game/AI_Jedi.cpp (520-548, 1591-1799,
6793-6979, 7407-7601, 7666) distinguish combat requests from held special
moves. Outcast retains its existing shared pain and victory paths. JK2MP
has no autonomous Jedi NPC loop. No campaign phase is inferred from a
matching player model.

* Academy SP handles Kyle's grab cooldown and pain lock, Alora's 120-unit
  spin gate and forward dual-run flip separately from navigation jumps.
  The latter checks ready state and lateral input before its one-in-seven
  draw. Tavion samples the beam three times, resolves the ground slam
  separately and can recharge on victory. NPC_spawn.cpp sets the initial
  undying flag even at zero charges on easy. First recharge releases it.
* Dark Rosh waits for a live partner. Kothos healing owns its hold until
  completion or interruption. Drain begins before the weapon lock. The
  break path releases only the linked lock (wp_saber.cpp 12587). Check
  last pulse, partner death and restored channel ownership in J9.
* Academy MP NPC_AI_Jedi.c (798-854, 5306-5535, 5796-5805, 5896-5984,
  6121-6169), NPC_reactions.c and w_force.c 2604-2683 drive server pain,
  ceiling release, shadow reveal, resisted speech and kill attribution
  before cleanup. Replica presentation consumes server state. Grounded
  Fett shares victory speech. OpenJK af116f2d special phases remain
  separate from the pinned arena behavior.
* Conversion owns missing custom voice banks and unconverted Kothos,
  sword, warmup and impact effects. Check the emitted declarations and
  play each cue before closing presentation. The held staff uses the
  converted beam. Mission scripting owns authored encounter phases.

J8 Release passed combat policy, native BSP and eight specialist job
checks. The staged DLL matched the linked module (SHA-256 prefix
4E6C87E55C91). The arena register has 72 actors including 14 added
duelists. All 335 distinct referenced MD5 mesh and animation paths exist.
The campaign staff resolves fx_scepterBeam and the package contains both
damage and sound declarations. These are asset and policy checks only.
J9 owns live linked damage, interruption, remote appearance and playback.

## J9 Locks, recovery and replication

Campaign restoration uses the saved actor and animator. The fixed pose
flag survives idAnimBlend::Restore but its frame blend does not. Rebuild
the last frame of BOTH_FORCEHEAL_START on matching Rosh channels only.
Do not pick a random alias or reclaim scripted poses. A failed Grip pilot
ejection now unwinds the selected channel. No save layout changes.

Raven d71d53e8 codemp NPC_AI_Jedi.c 5699-5806, NPC_behavior.c 542-746,
w_force.c 2983-2990 and w_saber.c 5913-6225, 6455-6508 separate the
following decisions.

* A follower checks the active goal and blocked destination before normal
  following. Visible target search precedes alerts and the leader's enemy.
  The horizontal clearance gate differs from full-distance retreat.
  Temporary order restoration and jumps on blocked routes need live checks.
* Ordinary attacks pursue the stored saber while the missile can still
  bounce. The separate follower condition requires a stationary active
  index. A dropped saber clears that index at w_saber.c 6508. Do not extend
  the ordinary pursuit exception to all pain states. The server owns the
  detached entity, retrieval and return. Replicas suppress the held hilt
  using a flag in the existing flight event. Check death and late join.
* Player and bot pressure arrives through player commands. Arena NPCs
  use their own behavior clock, release between decisions and bank Push
  hits instead of throwing a locked opponent. Hostility and the idle
  player exception apply before admission. Only one sweep sends each
  clash. A late peer receives equipment state, never historical sparks.
  Independent SP campaign specials and Outcast MP player control retain
  their own dispatch. JK2MP has no equivalent autonomous Jedi loop.

Qualification uses the staged Vulkan runtime, isolated profiles, muted
720p windows and FPS and light counters. See also the saber J9 checks.

### J9 staged checks

Release 66904d502, game DLL SHA-256
`0C3C79D17C5E26D8EA1A9E39C6F9EBD580D469555C9AE41F9E34993AE8EA438C`
matched the staged module. Combat policy and saber sweep fixtures passed.
The Yavin Kothos reload reached 240 health after 46 pulses with both
kneeling channels restored. The Pit2 Destroyer committed at 1488 ms and
exploded once at 4288 ms across reload. Mixed Luke and Tavion acquired
each other. Pit's three difficulty profiles loaded.

The old Yavin duel fixture placed the player's eye at (304, -4843, 470).
With zero input, g_debugMove reported allsolid at placement. The actor
slid to (131.42, -4652.76, 267.5). The new player and opponent start on
the lower shelf, with two world support and origin samples half a second
apart before each player exchange. No change to campaign collision or
the walkable normal threshold.

All three player starts passed twice in the Yavin1b matrix. All six
NPC pairs produced powered attacks in the first run. A player lock
outlasted the original dual trial, so the fixture allows time for
release. The extended run exposed a separate staff interruption, tracked
in the saber report. The complete matrix remains open.

FFA Raven passed the two-bot observer check. FFA2 failed the slot-zero
frame deadline. The server continued to report other slots after slot
zero stopped at frame 2504. MP bot qualification needs the slot's life
and command trace before classifying a gameplay failure.

### J9 Drain and committed attacks

The Yavin1b staff exchange at 115376 ms began a kata due at 119326.
At 117200 the grab reset both blades. The next AI decision drew the
saber and spent a queued kick, then Drain replaced that kick a frame
later. The first divergence was accepting the grab during weapon time.

Raven d71d53e8 code/game/wp_saber.cpp ForceDrain2 services a current
victim before rejecting new casts during weaponTime. PM_Weapon in
bg_pmove.cpp excludes both grab participants before saber input.
[ThinkNPC](../../src/game/jkx/ai/Jedi.cpp "jkxJedi::ThinkNPC") retains the
campaign timer and the controller's existing busy test. New casts wait,
active pulses continue and the paired pose defers the pending kick.
Outcast and MP do not enter this campaign branch. J9DrainTest covers
busy entry, sustained input, expiry and both ends of a grab. Repeat the
Yavin matrix and check for early attack replacement independently.

### J9 Drain follow-up

With the staged game DLL `2CA40788973B59B371DB2D0EA58EB82A13D5AB6DD8AEDD6A86251171B1288B82`,
Yavin1b produced powered cuts for all six NPC pairs and all three
player opponents. The matrix originally rejected a transition at
35808 ms. PM_SaberMoveOkayForKata in OpenJK code/game/bg_pmove.cpp
11202–11225 allows a start to become a kata on legacy controls.
Rechecking the recorded trace with this condition passed. The same
transition failed the new-control check and a replay of the original
staff-to-kick sequence still failed. The command fixture now pins legacy
controls. A sampled exchange does not guarantee a Drain draw.

See [G0 campaign channel and mode settings](jkx-systems-source-inventory.md#g0-campaign-channel-and-mode-settings) for split requests, combat gates and unchanged arena paths.

## X1 effect scheduling

Academy AI_Jedi.cpp starts scepter/beam for 10000 ms and cancels it when the hold ends. The offhand flash now pulses every 50 ms independently of attack traces. Restore remaps the next deadline and re-resolves the hilt without firing damage. Check release before the next deadline, then save and restore while holding. Earlier special phase work is in 7094f3f71 and 66904d502.

## X2 deflection and recovery

- Outcast 85f5846 and Academy d71d53e8 retain Jedi_PlayDeflectSound and two swat routes in wp_saber.cpp. OpenJK retains that distinction. In ef7bca9d1 and 01e4f2672 a successful randomized blade swat repeated the boss restriction on physical hilt contact. ResolveContacts now presents that swat directly. Physical hilt collisions still require SlapsThrownSaber. Both campaigns allow one clash and a living NPC voice request after strict expiry, choose one of three events, and reserve 3000 ms even if playback fails. The player lacks the required NPC state. Grip, drain and lightning use the same voice gate. Ordinary missile reflection stays silent.
- Academy duelist profiles use sndjedi banks. The native converter binds snd_deflect directly to prevent accidental Outcast Tavion and Reborn matches. The Academy archives lack these samples for saber_droid, reborn3, desann and luke. Keep their cooldown without substitute speech.
- Academy MP d71d53e8 NPC_AI_Jedi.c 5678–5722 and OpenJK separate the stationary active saber check in FollowLeader from the stored hilt in Jedi_Attack. The active throw and recall use linear trajectories. Disarm clears the index before the saber settles. Do not copy the follow-only exceptions onto retrieval. Retain the pain and lock gates, attack request, strict delay and 20 s recall timeout from 66904d502, f5a434097 and 7310df4b6. Pausing now shifts retrieval and wound deadlines and the replicated flight clock. Player and NPC flight clocks share elapsed pause handling.

See [X2 checks](jkx-sourcemap-qualification.md#x2-equipment-checks).

## X4 damage and corpse cleanup

Compare NPC_Jedi_Pain in 85f5846 and d71d53e8 with OpenJK and e8c6aa3a2. Campaign damage scopes the cause across the native callback. Academy considers Absorb or Protect on hostile pain after the push voice and ceiling release, even without a visible flinch. Use the callback damage and means for the threshold, retain skill, rank and boss gates. PainOnLegsOnly shares cartwheels and selects the crouch set by actor. Outcast keeps its own pose list. SaberBlockAt requests the campaign viewer's optional camera only after accepted evasions.

Academy MP runs its Jedi prelude before the ordinary arena pain reaction. JediDropJK3MP replaces only remaining cling channels after that response. Keep delay, grip interruption and style decisions in the arena owner. Outcast MP has no corresponding NPC duel path. Check pushes on ceilings, protected flinches and partial release independently of the campaign camera.

## X5 dialogue and voice routing

Compared NPC_JediConfusionSound and Jedi_Attack in Raven 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX 7094f3f71 and aeffa5110. Preserve OpenJK's Outcast bank choice where the original used CONFUSE1–2. JediResistanceCue skips the ordinary TAUNT/GLOAT family draw for Tavion, Desann and Academy campaign Alora. Campaign blocked speech and pending scripted voices suppress the request. Academy arena shares the choice with its own event gating.

RecordOpponentDeath admits the Academy allied Kyle flag-one exception against the player. VictoryLineSP keeps the SP team and actor deadlines. Grounded normal Fett and melee Reborn use delayed victory. JediApproachVictoryJK3 shares the Academy ten-second approach and single follow-up with the arena. Rocket troopers have a separate dispatcher. Verify distance, timeout, scripted interruption, grounded versus flying Fett and mid-approach restore.

## X9 Track and approach opponents

X9.1 compares the SP AI_Jedi and MP NPC_AI_Jedi decision paths, including Academy d71d53e8 and OpenJK 260c59c2. The server work builds on 7094f3f71, 66904d502 and f5a434097. JK2MP has no equivalent autonomous Jedi dispatch. This review does not generalize a campaign decision to multiplayer bots.

* **Ambush and cone.** Both campaigns and Academy arena actors share the vertical and horizontal ambush limits, including the exception directly below the actor. Campaign actors use the scripted enemy side, native bounds query, PVS and visibility. Reflected shots retain fallback selection. Collision enumeration can change the winner when several targets qualify. Campaign release uncloaks the actor. Academy server patrol evaluates approaching lit thrown sabers before LOS, stages the slot-zero watch and uses the unusual self or friendly danger predicate after player checks. The native actor never attacks itself.
* **Follow and pursuit.** The server checks stationary detached hilts before normal follow navigation. Combat still permits recovery during a bounce. Alert and leader handoffs require a live opponent on the sought side. The current goal supplies the jump trace and the blocked destination retry. Chase jumps use direct facing and their own trajectory. Ordinary launches honor the final script veto, ascending bot clip, support and glass tests. Native Q4 owns collision, route execution and head tracking.
* **Movement and arbitration.** Check the strafe timers and opposite probe, reciprocal wall flip opening, roam erosion and retained victory victim against their J4 through J9 producers. Hold facing during established Grip or a turn lock. Use live hilt identity for Grip, avoid igniting a flying blade and separate grounded Fett flame spacing from ranged spacing. Flight and sniper routing remain separate. Academy campaign idle rejects Rage recovery and artifacts and preserves dual and staff blades during gestures.
* **Spawn.** The arena selector from 95ede196c inverted Tavion_New flags. SP and MP both select scepter before sword, with the original default otherwise. The scepter role reuses the same model and sound bank while retaining its own Reborn profile. The arena weapon table still selects the saber. Full scepter combat is separate. JK2SP Jedi, Jedi2 and JediTrainer need native duelist media and repeated spawn checks. Academy RANDOM needs segmented student skins and combat definitions. Preserve OpenJK MASTER and RANDOM handling separately from the original MP trainer and pair. Keep all three spawn outcomes partial until those assets, authored choices and repeat activation are checked.

Review the updated ThinkNPC entries against the ceiling hold branch and the full decision function independently. The changed importer also serves mechanical, creature and voice mappings. Only the Tavion media selection changes there. Other actor dispatch, saber toggle, script callbacks and animation ownership retain their existing scope. No live verification is inferred from this review.

## X9 React and counter

Source review covers the SP AI_Jedi and ClientThink paths in Raven and OpenJK, and Academy's codemp NPC_AI_Jedi, NPC_combat, bg_saber, bg_pmove and w_force. Outcast MP has no corresponding autonomous Jedi dispatch. Compare the pursuit handoff at a18333f03 and the Academy flight and replica paths at c37e909e1 and 7310df4b6.

- Both campaign defenders require consecutive samples of the same opponent and blade before deriving a swing. Check melee reach with retail integer truncation. Preserve the equipped weapon's busy state and separate the flip deadline from ordinary jump recovery at equality. Ground support reactions use the actual campaign side, control and weapons before applying the Desann exception. The broadened JediLandingKnockdown signature carries these inputs.
- Academy hitscan uses the shooter and hit surface. Disruptor and concussion checks precede accepted damage. Boba uses his trooper animation owner. Concussion counts hits and dodges against one three-trace budget. The native trace, beam and fall presentation still own their outputs. The converter appends reaction bindings without renumbering existing campaign footsteps or arena poses.
- Both SP games reserve three seconds only after the living NPC's strict speech deadline. Academy requires hostility or the current enemy. The existing voice channel can suppress playback. G_AddVoiceEvent excludes non-NPCs. Compare 8605d14f3 and 9e753edb9 and the staged cultist3, Kothos and Kyle pushfail banks. Playback still depends on the selected bank.
- Academy MP has no active blocked-push cue. In d71d53e8 and OpenJK 260c59c2 the Jedi_PlayBlockedPushSound chain ends at Boba_StopKnockdown with no external caller. The adjacent PushVoiceJK3MP binding is the distinct EV_PUSHED zero-damage pain reaction under npc.trooper-pain.mp.n10. It remains enabled.
- Arena Jedi observe the first blade without allocating an opponent controller. Reject stale, interrupted and switched-weapon samples. Preserve the late block projection and dodge, spin and roll gates. Missile reflections do not enable melee counters. Wall travel rechecks support and forward clearance between decisions and releases on the corresponding side and deadline.
- Keep a lock or counter cut when alternate attack is queued. Active powers bypass only startup reserves. Recovery and pursuit precede command submission, then detached hilt simulation advances and replicates to observers including late join. Rechecked changed references to SaberActiveJK3MP, ArenaHiltDefinition, DamageAtContactMP and StartDisintegration. The attack and contact consumers still use the arena equipment owner, shared contact execution and existing presentation path.

These are source decisions. Check contested guards, switches, Boba's pose, support victims, interrupted wall travel and remote flight in the grouped Vulkan run.

## X9 Resolve boss phases

Compare the Raven campaign AI_Jedi and NPC_spawn calls with OpenJK, then follow the separate codemp server dispatcher. X9 retains the previous X4 actor and equipment paths at e8c6aa3a2 and a0d02150e. Outcast MP has no corresponding autonomous Jedi owner.

* Cloak uses actor type alongside class, weapon, pain and Drain checks. Both campaigns keep the strict pain deadline. Academy MP reasserts the target flag and uses the named NPC sound banks. Player and NPC Lightning reach the same server NPC receiver under Siege, immunity and Absorb checks. Shock uses the existing brightness consumer. Team power delivery still uses SendTeamPowerMP. Vehicle electrification remains with the seat owner.
* The two Academy shadow profiles now carry their own cue keys in both modes. Profile export keeps the campaign's random pair order and arena role identity independent of shared meshes. MP sounds use scene-local staging names. The explicit destroyer has a separate loop and damage definition, including when its animation bank is shared with another cultist.
* Tavion uses the staff flash for warmup, contacts and the ground strike, the sword's flash for its continuous arc and its separate weapon tag for recharge. The actor owns the extended invincibility pulses. Check the duration and axes on the equipped rigs. See [boss media](jkx-presentation-source-inventory.md#x9-resolve-boss-phases) for remaining graph differences.
* In codemp d71d53e8 the destroyer and early special phase path are absent. OpenJK af116f2d adds the explicit melee Reborn case. Keep NPC_Cultist_Destroyer as the ordinary cultist alias in both. The explicit profile pursues, starts Rage, commits at integer reach 32 or below, holds through target loss and resolves WP_Explode once before delayed removal. The existing body event supplies late observers. The early paired victim hold uses GrappleChannelsMP. Scepter calls are commented out and no arena producer was found for Tavion swordpower or paired Drain holds. Do not start campaign attacks from arena clips alone.
* Kothos healing holds and Rosh rise retain separate timers. Restore does not start a second attack. Kothos_PowerRosh is disabled at the caller in both SP trees. Check save/load during a healer interruption and loss of one partner. The shared saber contact consumer still routes attack bounce through PredictAttackBounce.

Source evidence and media availability do not establish live combat behavior.

## XL150 Ground ripples

JK3SP only. Tavion's ScepterDamageJK3 starts the authored slam effect and contact-normal ripple at the same hit. BossEffect reads three cylinder stages for four rings through the same parser as Academy vehicle impacts. Preserve the delayed pair, 550-unit visibility checks and the two material passes. ScepterSlamJK3 already excludes held and no-knockback victims and tests breakables for 100 damage before the radial actor filter. Earlier missing-branch notes describe the pre-X9 path. Confirm one volume per impact and compare airborne victims after refreshing the converted Academy duelists. Native lifetime checks passed. No live encounter claimed.

## XL190 Scepter effects

Academy SP AI_Jedi.cpp Tavion_ScepterDamage uses continuous throw strength. The slam effect owns its sound. The converter keeps alternate impact glow, steam and linked particle shaders for random selection per particle. Tavion_SithSwordRecharge uses the existing 200 and 300 ms clocks. Traced RunnerParticle through BSE SpawnRavenOffset to FxScheduler.cpp sphere offsets with two angles and sampled radius and height. Other variants lack these attacks. Contact fixtures passed. Check live effects, recharge and interruption after export.

### XL240 linked Rosh

The former AdjustHealthByDamage override is superseded by RoshTwinPresentJK3SP under CheckScriptDeath. Preserve the suppressor only on eligible opposing-client hits. The linked search still expects a living twin. See [campaign thresholds](jkx-mission-source-inventory.md#xl240-campaign-thresholds).

### XL320 Classic motion and shared decisions

SP_NPC_Jedi in the released Academy code cycles three students. JKX follows OpenJK's twelve eligible profiles with a maximum of twenty attempts to avoid Jaden's family. Both campaigns store the choice before retries and SHY. Kothos bit one chooses V, otherwise D. Rosh DARK wins over NOFORCE. These campaign gates leave MP dispatch intact. Non-cinematic random Jedi profiles and Outcast trainer exports remain open.

### XL360 Classic load and probe effects

ExportArenaNPC branches on the airborne probe model before importing its death graph. The Jedi Force profile, saber attachments and humanoid selection are unchanged. Recheck a mixed arena cast with a probe and a saber user.

### XL400 Campaign setup and shields

Academy SP RANDOM NPC_Jedi and explicit numbered roles use twelve student combat bindings sharing cast skins. Jaden exclusion stays with the spawner. Check color randomization and combat versus cinematic poses separately. Arena modular students remain missing.

### XL401 Arena settings and scripted props

NPC_AI_Jedi.c starts combustfire.mp3 once on CHAN_WEAPON at ignition before the repeated flame damage. ExportArenaNPC resolves the active Academy sample and reports its absence. BobaFlameJK3MP plays it at the four-second gate. The four installed Academy archives omit the recording. Verify one cue with the asset supplied and no substitute from Outcast.

### XL404 Voice banks and mounted combat

Bowcaster flight retains the enhanced beam and restores the authored shot cylinder and glow in both titles and modes. BindWalkerShotSP selects the AT-ST side shot before pilot handoff in both campaigns. ExportBoltCone and PresentBoltCone preserve independent line stages, scroll and model axes. Native BSE clamps the implicit Outcast millisecond to two, Academy specifies ten. Check moving heads, muzzle handoff and lifetime live.

### XL405 More Video and arena admission

Raven codemp FxScheduler rounds even fixed fractional counts and scales wide ranges with fx_countScale. Academy graphs opt in through ravenAcademyCount and BSE checks mode at playback. Both campaigns and Outcast MP keep their original count rounding. Preserve sound distribution alongside attenuation. Refresh converted declarations before checking delayed portal sounds, vehicle shots, fragments and moving attachments.

### XL406 Driver info and script assignments

NPC_stats.c saberColor and saber2Color feed the two hands independently in Academy arenas. CG_AddSaberBlade uses blue for an unspecified hand in an overridden pair and the saber blade defaults when both slots are zero. ExportArenaNPC preserves the authored overrides for PresentHiltsJK3MP. Check Trainer purple, Master green, Jedi yellow and Jedi2 orange after refreshing arena-cast on server and replica. Random student selection still needs the modular student rigs and authority draw.

### XL409 Classic Setup and gameplay

The Academy arena exporter binds the Seeker effect independently of Jedi power selection. Raven DeathFX in codeJK2, code and codemp dispatches CLASS_SEEKER at currentOrigin with the upwards small explosion. The two env/small_explode sources match. Map profiles and the deployable bind fx_seeker_death. NPC death and deployed self damage converge on the same presentation helper. The SP camera check survives the native freeze but passive and BS_CINEMATIC actors keep their order. Academy MP uses the existing PVS effect event. Check exhaustion, interruption, restoration and one visible burst per death. Other droid effects and missing event samples remain separate.

### XL411 Server information and frame events

Raven 14cea156 SP_NPC_Jedi in codemp checks TRAINER and otherwise chooses Jedi or Jedi2 when no type is supplied. OpenJK adds MASTER and RANDOM. Q3ArenaNPC.h retains MASTER but the RANDOM arena branch currently returns an empty role. The native character exporter needs modular student dependencies and server choice before accepting that extension. Check flags 1, 2 and 4 and explicit types on both peers.

### XL412 Classic passwords and world effects

Outcast SP NPC_Jedi dispatch selects Jedi2 on zero and Jedi otherwise, with the trainer flag taking priority. Separate retail skins, head surfaces, saber colors and Force settings feed the existing actor. Check trainer Pull, both random choices and actor colors. Voice banks remain open.

### XL417 Classic play and solo

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL418 Move demonstrations and effects

Academy SP NPC_stats.cpp customRGBA now passes the species name through combat and scene definitions. The NPC rolls one of 48 authored RGB entries across six palettes at spawn. Existing SP_NPC_Jedi explicit choices, twelve random profiles and player-family rerolls stay with the spawner. Check regenerated students and Academy1 scene actors across save/load. MP random tint and independent hilt colors need synchronized appearance state.

### XL419 Classic demos and actor dispatch

Outcast NPCs.cfg selects jedi1 for Jedi and JediTrainer, jedi2 for Jedi2. ExportJK2Duelist and ExportJK2NpcVoices bind those voice profiles and 43 samples through the existing SP voice bank. Check converted random and trainer voices. Separate animation-event gaps remain. Missing Outcast shadowtrooper death and stormtrooper bodyfall samples require source assets. Academy t1_sour needs its cast and clip playback to check BOTH_CIN_13 primary shots at 189, 220 and 240.

### XL422 Controls and contact effects

Academy MP PM_Weapon selects BOTH_ATTACK4 for a scoped disruptor shot before the usual weapon animation. Boba_FireDecide shares the torso request with ordinary infantry and grenadiers only on actual firing. A cancelled guided attempt still has no discharge. Refresh the humanoid library before checking scoped shots, a cancelled hard guided attempt and two-client infantry WEAPON_CUE and E11_LAUNCH at 2300 plus or minus 2 with damage 10. Keep profile credit pending that existing gate.

### XL425 Controls and actor effects

Runner graphs now dispatch linked sparks, blood sparks, shaft arcs and traced Academy bolt endpoints. Preserve child count and delay in native conversion and BSE. Dispatch inventory covers 1,184 of 1,184 Academy and 558 of 559 Outcast placements including specialized Kejim handlers. The asset owner must locate explode1 for yavin_courtyard. Check visible endpoint clipping and nested playback in both campaigns. Dispatch counts alone cannot verify rendering.

### XL428 Classic Setup and arena callbacks

FxScheduler world-origin Sound stages retain independent burst, delay and cull decisions on export. Sound ranges follow snd_dma, 256 to 1506 for SP and Academy arena and 80 to 1330 in Outcast arena. Check Galak, Scepter, target beam, weather fizz, panel flash, emplaced destruction and turbo. Outcast MP detpack honors its 1200 cull and autoLOD. Academy MP ignores that field. Explicit client CHAN_WEAPON and trap channel ownership remain open.

### XL430 Multiplayer titles and NPC cues

Grounded NPC travel applies the duck cap after command scaling. Both Academy modes resolve the equipped crouch walks. Campaign holds BOTH_CROUCH1, arena uses BOTH_CROUCH1IDLE. Q4 owns collision and leg playback. Outcast retains its existing bindings and Outcast MP has no corresponding NPC path. Check 64 ms contact, boot clearance, reverse travel and remote playback.

Academy arena NPCs resolve animation sound events by model folder. Stormtroopers inherit the skeleton bank by include. Cultists, Reborn and Tuskens use standalone banks with the existing locomotion slots preserved. The NPC path has no player corpse queue. Missing Outcast shadowtrooper death samples and Academy hand-loss impacts still need source assets and a clip playback check.

### XL436 Classic video and character surfaces

Academy SP SET_SKIN resolves scripted names against generated surface remaps on the current rig. The duelist plan requests separate shader slots for affected models and emits default and possessed Tavion bindings from retail skins. Missing remaps keep the current actor, equipment and animation. Check kor2 transitions and reload after asset refresh.

Release build, 198 UI model checks, 163 interaction checks and focused native fixtures passed. The native Academy plan selected two Tavion exports. Isolated output stems each yielded 21 distinct shader slots. Installed meshes were preserved. Pending grouped Vulkan review of menu alignment, flares, scripted skin changes, corpse fade and Siege particle playback.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.
