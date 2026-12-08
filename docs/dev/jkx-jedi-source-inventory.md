# Outcast and JKX Jedi NPC function and variable crosswalk

Source baseline: JKX `7e4bfa8b4`, Outcast single-player OpenJK `260c59c2`. Start here for Luke, Tavion, Desann, Reborn and Shadowtrooper decisions. Use the [saber crosswalk](jkx-saber-source-inventory.md) for shared move execution and contact, the [Force crosswalk](jkx-force-source-inventory.md) for power execution, and the [NPC crosswalk](jkx-npc-source-inventory.md) for inherited orders and perception.

## Decision order

In [`Combat`](../../src/game/jkx/ai/Jedi.cpp#L5590), an active chase jump faces the opponent and returns an attack decision. Otherwise a blocked route can hand the tick to Hunt. On fallthrough, combat timers run before the distance decision. The actor updates enemy memory, checks Grip again because distance can start it, faces, considers evasion, applies movement timers and arbitrates attacks. A distance-phase attack request survives a later hold. These boundaries separate a missing tactical request from a request rejected by movement or saber playback.

## Function crosswalk

The M identifiers correspond to the [saber decision rows](jkx-saber-source-inventory.md#m078). Links below point to the current source definitions. A pairing identifies an owner or a group of cooperating owners. Branch-level evidence is listed separately.

| ID | Outcast SP | JKX owner or helpers | Decision or boundary |
|---|---|---|---|
| <a id="m078"></a>M078 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L20760), [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L384) | Assets are prepared during conversion. Runtime visibility is actor state. |
| <a id="m079"></a>M079 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3810) | Push resistance chooses a reaction and plays its associated sound. |
| <a id="m080"></a>M080 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5205) | The actor owns deflection speech and its debounce. |
| <a id="m081"></a>M081 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5229) | Mind-trick resistance includes actor-specific feedback. |
| <a id="m082"></a>M082 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L384) | Cloak and decloak share one state-changing method. |
| <a id="m083"></a>M083 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L400) | Eligibility and changing visibility have separate owners. |
| <a id="m084"></a>M084 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [`jkxJedi::AdjustAggression`](../../src/game/jkx/ai/Jedi.cpp#L608) | Adjust mutable aggression within the actor’s allowed range. |
| <a id="m085"></a>M085 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79), [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1275) | Roaming and post-kill behavior can each lower aggression. |
| <a id="m086"></a>M086 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1324) | Rate a newly acquired opponent before ordinary combat. |
| <a id="m087"></a>M087 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5271) | Chatter and team speech deadlines can suppress a taunt. |
| <a id="m088"></a>M088 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4631) | Test whether the direct approach has clearance and support. |
| <a id="m089"></a>M089 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1542), [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4631) | Validate an intended step before submitting a native movement goal. |
| <a id="m090"></a>M090 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5453), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1487), [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4864) | A blocked approach may hunt or jump. A successful hunt ends that decision tick. |
| <a id="m091"></a>M091 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1638) | Combat distance chooses advance or retreat and delegates the step. |
| <a id="m092"></a>M092 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1559), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1589) | Choose a lateral order separately from executing it. |
| <a id="m093"></a>M093 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2075), [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2167) | Style selection observes actor restrictions and a change debounce. |
| <a id="m094"></a>M094 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5529), [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5590), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L593), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1638) | Distance can request an attack before the final attack decision. |
| <a id="m095"></a>M095 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L583), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L593) | Predict the opponent and measure reach in world space. |
| <a id="m096"></a>M096 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1432) | Turn toward the opponent unless another action owns facing. |
| <a id="m097"></a>M097 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5573), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1638), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1589) | Apply held directions and release a rejected lateral step. |
| <a id="m098"></a>M098 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5498), [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2089), [`jkxJedi::AdjustAggression`](../../src/game/jkx/ai/Jedi.cpp#L608) | Update roam, strafe and saber-event state before distance arbitration. |
| <a id="m099"></a>M099 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [`jkxJedi::DodgeInstantShot`](../../src/game/jkx/ai/Jedi.cpp#L3244) | Instant-shot reaction uses the shooter and hit location. |
| <a id="m100"></a>M100 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2616), [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2701), [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h#L744), [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h#L766) | Acrobatics require a legal choice and a clear trajectory. |
| <a id="m101"></a>M101 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2562), [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h#L226) | Choose a delay, then store the actor’s defensive deadlines. |
| <a id="m102"></a>M102 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2189) | Rank and actor rules influence reaction eligibility. |
| <a id="m103"></a>M103 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515) | Busy-state checks consult the current move and animation. |
| <a id="m104"></a>M104 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2291), [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2198) | Read the incoming blade before choosing a defense. Contact resolution has a different owner. |
| <a id="m105"></a>M105 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [`jkxJedi::EvadeApproach`](../../src/game/jkx/ai/Jedi.cpp#L3056), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2291) | Approach evasion can request movement or leave the current action running. |
| <a id="m106"></a>M106 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1419) | Candidate selection checks the cone before adopting an opponent. |
| <a id="m107"></a>M107 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5323) | Inaction can lead to speech or style decisions. |
| <a id="m108"></a>M108 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1914), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1904) | Choose a request. The shared controller determines whether a cut can start. |
| <a id="m109"></a>M109 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5359) | Respond to enemy movement while other actions constrain attacks. |
| <a id="m110"></a>M110 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4864), [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2670), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2859), [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2996) | Select a jump, check its native hull trajectory, and maintain pursuit while airborne. |
| <a id="m111"></a>M111 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5590), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5734), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1214) | Actor dispatch, pursuit and combat arbitration span several methods. |
| <a id="m112"></a>M112 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L811), [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L846), [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L697) | Damage classification, pain animation and subsequent recovery are distinct. |
| <a id="m113"></a>M113 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579), [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1035), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1214) | An alert can change patrol behavior before an opponent is acquired. |
| <a id="m114"></a>M114 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L293) | The ambush check owns eligibility while the actor is waiting. |
| <a id="m115"></a>M115 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L333) | Release a held ceiling pose when the ambush begins. |
| <a id="m116"></a>M116 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4365), [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4375), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L886) | The Jedi requests recovery of its hilt. Player equipment has a separate input path. |
| <a id="m117"></a>M117 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1163), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4691) | A follower may acquire an enemy or jump to its leader. |
| J01 | [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201), [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h#L202) | Distributed initialization and expiry checks. Retail explicitly initializes named timers. Missing integer spawn keys read as zero at the normal JKX timer checks. Individual nonzero or negative defaults must be compared at their readers. |
| J02 | [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467) | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5734) | Retail dispatch distinguishes follow-leader behavior from default Jedi behavior. JKX enters via the native actor and dispatches tactical or inherited behavior there. |

The index includes local DuelTraceEnabled instrumentation. Commented retail experiments such as Jedi_FaceEntity do not establish active requirements. The historical source audit records why tracking and flight branches with no live caller were excluded from active-duel gaps.


## Variable crosswalk

| ID | Outcast state or input | JKX state or consumer | Meaning and lifetime |
|---|---|---|---|
| JV01 | [`NPC->stats.aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L238) | [`aggression`](../../src/game/jkx/ai/Jedi.cpp#L612) | Mutable actor aggression. Read again for approach, retreat and attacks. |
| JV02 | [`NPCInfo->rank`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L350) | [`npc_rank`](../../src/game/jkx/ai/Jedi.cpp#L217) | Rank classification. The JKX accessor translates authored text to a decision rank. |
| JV03 | [`ps.saberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L691) | [`saberAnimLevel`](../../src/game/jkx/ai/Jedi.h#L267) | Current style. Actor identity and rank can limit a requested change. |
| JV04 | [`ps.saberEventFlags`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L797) | [`saberEventFlags`](../../src/game/jkx/ai/Jedi.cpp#L2090) | Event bits consumed during combat-timer processing. A flag can influence the next decision after contact. |
| JV05 | [`enemyLastSeenLocation`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L645) | [`enemy.lastKnownPosition`](../../src/game/jkx/ai/Jedi.cpp#L5621) | World-space enemy position. JKX guards the write against locked and unsupported origins. |
| JV06 | [`enemyLastSeenTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4320) | [`enemyLastSeenTime / seenDuelEnemy`](../../src/game/jkx/ai/Jedi.cpp#L5624) | Last sighting in game milliseconds. JKX also tags the opponent by spawn ID for subsequent hunts. |
| JV07 | [`enemy_dest`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`predicted`](../../src/game/jkx/ai/Jedi.cpp#L595) | Predicted world-space destination for this decision tick. A routed goal may differ. |
| JV08 | [`ucmd.forwardmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L507) | [`duel_forwardmove`](../../src/game/jkx/ai/Jedi.cpp#L1219) | Signed movement intent. JKX retains the request across decision and native movement ticks. |
| JV09 | [`ucmd.rightmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L508) | [`duel_rightmove`](../../src/game/jkx/ai/Jedi.cpp#L1869) | Signed lateral input. The pending native step can be rejected by clearance checks. |
| JV10 | [`roamTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L114) | [`roamTime`](../../src/game/jkx/ai/Jedi.cpp#L1301) | Aggression reevaluation. Named game-time deadline. |
| JV11 | [`chatter`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L115) | [`chatter`](../../src/game/jkx/ai/Jedi.cpp#L1350) | Speech eligibility. Named game-time deadline. |
| JV12 | [`strafeLeft`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L116) | [`strafeLeft`](../../src/game/jkx/ai/Jedi.cpp#L1564) | Left strafe duration. Named game-time deadline. |
| JV13 | [`strafeRight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L117) | [`strafeRight`](../../src/game/jkx/ai/Jedi.cpp#L1565) | Right strafe duration. Named game-time deadline. |
| JV14 | [`noStrafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L118) | [`noStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1578) | Next strafe eligibility. Named game-time deadline. |
| JV15 | [`walking`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L119) | [`walking`](../../src/game/jkx/ai/Jedi.cpp#L1219) | Walk request duration. Named game-time deadline. |
| JV16 | [`taunting`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L120) | [`taunting`](../../src/game/jkx/ai/Jedi.cpp#L1220) | Taunt movement and attack restrictions. Named game-time deadline. |
| JV17 | [`parryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L121) | [`parryTime`](../../src/game/jkx/ai/Jedi.cpp#L852) | Guard or counter window. Named game-time deadline. |
| JV18 | [`parryReCalcTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L122) | [`parryReCalcTime`](../../src/game/jkx/ai/Jedi.cpp#L2257) | Next defensive reassessment. Named game-time deadline. |
| JV19 | [`forceJumpChasing`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L123) | [`forceJumpChasing`](../../src/game/jkx/ai/Jedi.cpp#L4699) | Ongoing pursuit jump. Named game-time deadline. |
| JV20 | [`jumpChaseDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L124) | [`jumpChaseDebounce`](../../src/game/jkx/ai/Jedi.cpp#L2891) | Next chase-jump opportunity. Named game-time deadline. |
| JV21 | [`saberLevelDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L131) | [`saberLevelDebounce`](../../src/game/jkx/ai/Jedi.cpp#L2175) | Next style change. Named game-time deadline. |
| JV22 | [`noRetreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L132) | [`noRetreat`](../../src/game/jkx/ai/Jedi.cpp#L1704) | Retreat suppression. Named game-time deadline. |
| JV23 | [`attackDelay`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L778) | [`attackDelay`](../../src/game/jkx/ai/Jedi.cpp#L1196) | Attack eligibility. Named game-time deadline. |
| JV24 | [`gloatTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5080) | [`gloatTime`](../../src/game/jkx/ai/Jedi.cpp#L1247) | Post-kill behavior. Named game-time deadline. |
| JV25 | [`noturn`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L134) | [`noturn`](../../src/game/jkx/ai/Jedi.cpp#L5414) | Facing suppression. Named game-time deadline. |
| JV26 | [`ps.saberInFlight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L217) | [`SaberInFlight()`](../../src/game/jkx/ai/Jedi.cpp#L4251) | Retail flag becomes a derived flight query. Used for attack and hilt-recovery decisions. |
| JV27 | [`ps.saberMove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L782) | [`saberMoves.Current()`](../../src/game/jkx/ai/Jedi.cpp#L1935) | Current held move belongs to the shared controller. AI reads it when deciding whether a counter is available. |
| JV28 | [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L753) | [`WeaponBusy()`](../../src/game/jkx/ai/Jedi.cpp#L2159) | Related eligibility query. A retail weapon countdown and a JKX busy decision are different representations. |
| JV29 | [`forcePowersActive / FP_GRIP`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L770) | [`gripping`](../../src/game/jkx/ai/Jedi.cpp#L5627) | Grip-specific query sampled after combat distance. Other active powers require their own checks. |
| JV30 | [`NPC_class`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L213) | [`npcClass / npc_class`](../../src/game/jkx/ai/Jedi.cpp#L224) | Actor classification. Named boss overrides can also inspect the entity definition. Rank and saber style remain separate inputs. |

The JKX-only fields [`observedBase / observedTip`](../../src/game/jkx/ai/Jedi.h#L261) cache blade endpoints for threat prediction. [`phaseEnd`](../../src/game/jkx/ai/Jedi.h#L269) belongs to the tactical phase. The shared move controller owns the committed move and its animation boundary. Mapping either deadline to every retail weapon timer would confuse two independent decisions.

The actor’s [`Save`](../../src/game/jkx/ai/Jedi.cpp#L341) and [`Restore`](../../src/game/jkx/ai/Jedi.cpp#L357) serialize the observed attacker and blade endpoints, controller, style, phase and attack deadlines, and counter flag. Restore also asks the controller to restore its lock pose. These are storage relationships, not a save/load test result.

## Actor-specific branches and evidence

The same combat loop can choose different actions for different actors. The [`rear attack check`](../../src/game/jkx/ai/Jedi.cpp#L1804) passes distinct Tavion and Desann flags alongside rank and style. The [`pain defense check`](../../src/game/jkx/ai/Jedi.cpp#L851) passes a Desann override. Shadowtrooper cloaking has its own eligibility check (M083). A Pit fight between Luke and Tavion does not exercise all those branches.

The [active source audit](jkx-sp-parity.md#active-ai_jedi-source-inventory) accounts for retail entries including timer initialization. The [Jedi qualification record](jkx-sp-parity.md#active-jedi-decision-port-qualification-on-41352d598) describes the encounters that actually ran. The later [decision-order audit](jkx-sp-parity.md#jedi-combat-decision-order-2026-12-07) and [navigation corrections](jkx-sp-parity.md#jedi-combat-navigation-corrections-2026-12-07) qualify specific branches. This crosswalk adds source evidence only.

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

- [`JediRandomInt`](../../src/game/jkx/ai/Jedi.cpp#L43)
- [`CombatPhase`](../../src/game/jkx/ai/Jedi.cpp#L47)
- [`State_Legs_SaberDuck`](../../src/game/jkx/ai/Jedi.cpp#L71)
- [`LateralEvasionActive`](../../src/game/jkx/ai/Jedi.cpp#L91)
- [`WallRunSide`](../../src/game/jkx/ai/Jedi.cpp#L98)
- [`State_Legs_SaberEvasion`](../../src/game/jkx/ai/Jedi.cpp#L105)
- [`State_Legs_JediJump`](../../src/game/jkx/ai/Jedi.cpp#L114)
- [`State_Legs_SaberSpin`](../../src/game/jkx/ai/Jedi.cpp#L162)
- [`State_Legs_SaberPain`](../../src/game/jkx/ai/Jedi.cpp#L167)
- [`State_Legs_ForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L173)
- [`State_Torso_SaberMove`](../../src/game/jkx/ai/Jedi.cpp#L182)
- [`Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201)
- [`Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp#L263)
- [`CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L293)
- [`ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L333)
- [`Save`](../../src/game/jkx/ai/Jedi.cpp#L341)
- [`Restore`](../../src/game/jkx/ai/Jedi.cpp#L357)
- [`IsShadowtrooper`](../../src/game/jkx/ai/Jedi.cpp#L380)
- [`SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L384)
- [`CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L400)
- [`OnDeath`](../../src/game/jkx/ai/Jedi.cpp#L413)
- [`RejectPhase`](../../src/game/jkx/ai/Jedi.cpp#L454)
- [`StartPhase`](../../src/game/jkx/ai/Jedi.cpp#L461)
- [`StartMove`](../../src/game/jkx/ai/Jedi.cpp#L557)
- [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L583)
- [`EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L593)
- [`AdjustAggression`](../../src/game/jkx/ai/Jedi.cpp#L608)
- [`InChaseRoll`](../../src/game/jkx/ai/Jedi.cpp#L618)
- [`ProtectedPainLegs`](../../src/game/jkx/ai/Jedi.cpp#L626)
- [`HasProtectedPainPose`](../../src/game/jkx/ai/Jedi.cpp#L680)
- [`CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L697)
- [`PainOnLegsOnly`](../../src/game/jkx/ai/Jedi.cpp#L702)
- [`PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp#L708)
- [`PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp#L728)
- [`Damage`](../../src/game/jkx/ai/Jedi.cpp#L766)
- [`AreAllies`](../../src/game/jkx/ai/Jedi.cpp#L772)
- [`ReceivesAlliedHit`](../../src/game/jkx/ai/Jedi.cpp#L782)
- [`AlliedSplashDamage`](../../src/game/jkx/ai/Jedi.cpp#L787)
- [`AdjustHealthByDamage`](../../src/game/jkx/ai/Jedi.cpp#L792)
- [`DamageFrom`](../../src/game/jkx/ai/Jedi.cpp#L799)
- [`Pain`](../../src/game/jkx/ai/Jedi.cpp#L811)
- [`PlayPainSound`](../../src/game/jkx/ai/Jedi.cpp#L826)
- [`ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L846)
- [`ReadLitThrow`](../../src/game/jkx/ai/Jedi.cpp#L1017)
- [`CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1035)
- [`FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1163)
- [`SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp#L1206)
- [`ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1214)
- [`RecordOpponentDeath`](../../src/game/jkx/ai/Jedi.cpp#L1238)
- [`BehaviorInterval`](../../src/game/jkx/ai/Jedi.cpp#L1250)
- [`VictorySpeech`](../../src/game/jkx/ai/Jedi.cpp#L1254)
- [`UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1275)
- [`RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1324)
- [`ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp#L1353)
- [`RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1413)
- [`FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1432)
- [`CanMove`](../../src/game/jkx/ai/Jedi.cpp#L1441)
- [`UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp#L1448)
- [`HoldingStrongGrip`](../../src/game/jkx/ai/Jedi.cpp#L1478)
- [`CanTurn`](../../src/game/jkx/ai/Jedi.cpp#L1483)
- [`MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1487)
- [`UpdateRunStatus`](../../src/game/jkx/ai/Jedi.cpp#L1502)
- [`Rank`](../../src/game/jkx/ai/Jedi.cpp#L1528)
- [`StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1542)
- [`RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1559)
- [`ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1589)
- [`TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1638)
- [`AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp#L1782)
- [`SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1854)
- [`SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp#L1865)
- [`CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1904)
- [`AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1914)
- [`ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp#L1940)
- [`CanFlipOver`](../../src/game/jkx/ai/Jedi.cpp#L1961)
- [`CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp#L1985)
- [`ControlledSaber`](../../src/game/jkx/ai/Jedi.cpp#L1997)
- [`TryAttack`](../../src/game/jkx/ai/Jedi.cpp#L2016)
- [`FixedSaberStyle`](../../src/game/jkx/ai/Jedi.cpp#L2064)
- [`AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2075)
- [`RecordSaberEvent`](../../src/game/jkx/ai/Jedi.cpp#L2085)
- [`ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2089)
- [`WeaponBusy`](../../src/game/jkx/ai/Jedi.cpp#L2159)
- [`CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2167)
- [`QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2189)
- [`ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2198)
- [`SpecialOnlySaberPose`](../../src/game/jkx/ai/Jedi.cpp#L2272)
- [`SpecialAttackPose`](../../src/game/jkx/ai/Jedi.cpp#L2279)
- [`SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2291)
- [`SaberBlockAt`](../../src/game/jkx/ai/Jedi.cpp#L2332)
- [`SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2562)
- [`EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2616)
- [`JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2670)
- [`JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2701)
- [`PlayJumpTakeoff`](../../src/game/jkx/ai/Jedi.cpp#L2757)
- [`JumpOffGroundActor`](../../src/game/jkx/ai/Jedi.cpp#L2787)
- [`JumpFromSupport`](../../src/game/jkx/ai/Jedi.cpp#L2833)
- [`JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2859)
- [`ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2996)
- [`LockInput`](../../src/game/jkx/ai/Jedi.cpp#L3033)
- [`PushLockOpponent`](../../src/game/jkx/ai/Jedi.cpp#L3042)
- [`RequestEvasionPush`](../../src/game/jkx/ai/Jedi.cpp#L3047)
- [`EvadeApproach`](../../src/game/jkx/ai/Jedi.cpp#L3056)
- [`CanGuardHeldBlade`](../../src/game/jkx/ai/Jedi.cpp#L3173)
- [`PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp#L3182)
- [`TrySaberMeleeParry`](../../src/game/jkx/ai/Jedi.cpp#L3196)
- [`DodgeInstantShot`](../../src/game/jkx/ai/Jedi.cpp#L3244)
- [`SaberStartMissileBlockCheck`](../../src/game/jkx/ai/Jedi.cpp#L3327)
- [`TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp#L3385)
- [`UpdatePhase`](../../src/game/jkx/ai/Jedi.cpp#L3441)
- [`ForceTrace`](../../src/game/jkx/ai/Jedi.cpp#L3489)
- [`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3500)
- [`ResistLightning`](../../src/game/jkx/ai/Jedi.cpp#L3611)
- [`ResistPoseUsesBothChannels`](../../src/game/jkx/ai/Jedi.cpp#L3625)
- [`RepelGrip`](../../src/game/jkx/ai/Jedi.cpp#L3630)
- [`PushGripCaster`](../../src/game/jkx/ai/Jedi.cpp#L3643)
- [`BreakGrip`](../../src/game/jkx/ai/Jedi.cpp#L3650)
- [`HoldForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3668)
- [`PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp#L3687)
- [`ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3746)
- [`PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3810)
- [`ReactToProtectedThrowTargets`](../../src/game/jkx/ai/Jedi.cpp#L3861)
- [`ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3874)
- [`ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3888)
- [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3943)
- [`ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp#L4075)
- [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4091)
- [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4127)
- [`TransferHeldHilt`](../../src/game/jkx/ai/Jedi.cpp#L4232)
- [`SaberInFlight`](../../src/game/jkx/ai/Jedi.cpp#L4251)
- [`ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4255)
- [`SlapsThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4281)
- [`KnocksAwayFlyingBlade`](../../src/game/jkx/ai/Jedi.cpp#L4293)
- [`KnockAwayThrow`](../../src/game/jkx/ai/Jedi.cpp#L4304)
- [`DeflectThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4311)
- [`LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp#L4324)
- [`DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4344)
- [`RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4365)
- [`UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4375)
- [`ThrowViewAngles`](../../src/game/jkx/ai/Jedi.cpp#L4427)
- [`ThrownSaberAim`](../../src/game/jkx/ai/Jedi.cpp#L4436)
- [`UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4440)
- [`PresentThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4589)
- [`ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4631)
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4664)
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4670)
- [`FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4691)
- [`ApplyChaseCommand`](../../src/game/jkx/ai/Jedi.cpp#L4783)
- [`ChaseWallLanding`](../../src/game/jkx/ai/Jedi.cpp#L4791)
- [`PreferredChaseArc`](../../src/game/jkx/ai/Jedi.cpp#L4819)
- [`TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4864)
- [`ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp#L5066)
- [`MaxBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5083)
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5087)
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5091)
- [`PresentBlade`](../../src/game/jkx/ai/Jedi.cpp#L5100)
- [`CurrentBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5112)
- [`UpdateBladeTravel`](../../src/game/jkx/ai/Jedi.cpp#L5117)
- [`UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp#L5140)
- [`PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5205)
- [`PlayLockPushedVoice`](../../src/game/jkx/ai/Jedi.cpp#L5218)
- [`ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5229)
- [`PursuitSpeech`](../../src/game/jkx/ai/Jedi.cpp#L5248)
- [`BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5271)
- [`PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp#L5296)
- [`IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp#L5311)
- [`CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5323)
- [`CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5359)
- [`Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5453)
- [`CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5498)
- [`CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5529)
- [`TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5573)
- [`Combat`](../../src/game/jkx/ai/Jedi.cpp#L5590)
- [`UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp#L5684)
- [`ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5734)
- [`GetWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L6208)

### JediTactics.h

- [`JediRankStyle`](../../src/game/jkx/ai/JediTactics.h#L9)
- [`JediOpeningStyle`](../../src/game/jkx/ai/JediTactics.h#L23)
- [`JediSaberStyle`](../../src/game/jkx/ai/JediTactics.h#L42)
- [`JediLockInput`](../../src/game/jkx/ai/JediTactics.h#L61)
- [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79)
- [`JediPositionalLunge`](../../src/game/jkx/ai/JediTactics.h#L89)
- [`JediRearTraceRange`](../../src/game/jkx/ai/JediTactics.h#L95)
- [`JediPickBackStab`](../../src/game/jkx/ai/JediTactics.h#L112)
- [`JediRequestsGroundedSaber`](../../src/game/jkx/ai/JediTactics.h#L122)
- [`JediAllowsLocomotion`](../../src/game/jkx/ai/JediTactics.h#L126)
- [`JediRearAttack`](../../src/game/jkx/ai/JediTactics.h#L142)
- [`JediUsesAttackQuadrant`](../../src/game/jkx/ai/JediTactics.h#L159)
- [`JediAttackFromQuad`](../../src/game/jkx/ai/JediTactics.h#L165)
- [`JediBreakGrip`](../../src/game/jkx/ai/JediTactics.h#L185)
- [`JediLateralFlip`](../../src/game/jkx/ai/JediTactics.h#L191)
- [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h#L202)
- [`JediWalkButton`](../../src/game/jkx/ai/JediTactics.h#L207)
- [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h#L226)
- [`JediCloseDefense`](../../src/game/jkx/ai/JediTactics.h#L262)
- [`JediFailedStrafe`](../../src/game/jkx/ai/JediTactics.h#L284)
- [`JediJumpGuard`](../../src/game/jkx/ai/JediTactics.h#L305)
- [`JediStrongJump`](../../src/game/jkx/ai/JediTactics.h#L316)
- [`JediFlipTarget`](../../src/game/jkx/ai/JediTactics.h#L326)
- [`JediTryFlipAttack`](../../src/game/jkx/ai/JediTactics.h#L333)
- [`JediInPowerRange`](../../src/game/jkx/ai/JediTactics.h#L339)
- [`JediHoldThrow`](../../src/game/jkx/ai/JediTactics.h#L344)
- [`JediReleaseThrow`](../../src/game/jkx/ai/JediTactics.h#L348)
- [`JediFlipYaw`](../../src/game/jkx/ai/JediTactics.h#L353)
- [`JediRangedOpportunity`](../../src/game/jkx/ai/JediTactics.h#L363)
- [`JediGripThrower`](../../src/game/jkx/ai/JediTactics.h#L374)
- [`JediChooseHandPower`](../../src/game/jkx/ai/JediTactics.h#L380)
- [`JediCanStartChannel`](../../src/game/jkx/ai/JediTactics.h#L385)
- [`JediMatchSpeed`](../../src/game/jkx/ai/JediTactics.h#L394)
- [`JediTauntResponse`](../../src/game/jkx/ai/JediTactics.h#L420)
- [`JediGripTaunt`](../../src/game/jkx/ai/JediTactics.h#L429)
- [`JediHitGloat`](../../src/game/jkx/ai/JediTactics.h#L438)
- [`JediAttackVoice`](../../src/game/jkx/ai/JediTactics.h#L446)
- [`JediTauntEvent`](../../src/game/jkx/ai/JediTactics.h#L452)
- [`JediPursuitSpeech`](../../src/game/jkx/ai/JediTactics.h#L466)
- [`JediCombatIdle`](../../src/game/jkx/ai/JediTactics.h#L479)
- [`JediSwingApproaches`](../../src/game/jkx/ai/JediTactics.h#L502)
- [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515)
- [`JediLowJump`](../../src/game/jkx/ai/JediTactics.h#L521)
- [`JediEvasionCharge`](../../src/game/jkx/ai/JediTactics.h#L529)
- [`JediCanUseWall`](../../src/game/jkx/ai/JediTactics.h#L535)
- [`JediLandingKnockdown`](../../src/game/jkx/ai/JediTactics.h#L542)
- [`JediJumpOffDirection`](../../src/game/jkx/ai/JediTactics.h#L552)
- [`JediTakeoffClip`](../../src/game/jkx/ai/JediTactics.h#L565)
- [`JediLandingClip`](../../src/game/jkx/ai/JediTactics.h#L572)
- [`JediChaseLanding`](../../src/game/jkx/ai/JediTactics.h#L593)
- [`JediFacingCommand`](../../src/game/jkx/ai/JediTactics.h#L610)
- [`JediFacingEnemy`](../../src/game/jkx/ai/JediTactics.h#L621)
- [`JediUpdateLastSeenLocation`](../../src/game/jkx/ai/JediTactics.h#L629)
- [`JediRecentOpponent`](../../src/game/jkx/ai/JediTactics.h#L633)
- [`CheckForStrongAttackMomentum`](../../src/game/jkx/ai/JediTactics.h#L639)
- [`ThrowRadius`](../../src/game/jkx/ai/JediTactics.h#L653)
- [`JediThrowStrength`](../../src/game/jkx/ai/JediTactics.h#L658)
- [`ForceThrowHold`](../../src/game/jkx/ai/JediTactics.h#L668)
- [`JediPainDefenseDelay`](../../src/game/jkx/ai/JediTactics.h#L673)
- [`JediRetryFollowJump`](../../src/game/jkx/ai/JediTactics.h#L686)
- [`JediHuntResult`](../../src/game/jkx/ai/JediTactics.h#L691)
- [`JediChaseStep`](../../src/game/jkx/ai/JediTactics.h#L712)
- [`JediJumpFloorProbe`](../../src/game/jkx/ai/JediTactics.h#L725)
- [`JediWallJumpEligible`](../../src/game/jkx/ai/JediTactics.h#L733)
- [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h#L744)
- [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h#L766)
- [`JediDuckDuration`](../../src/game/jkx/ai/JediTactics.h#L775)
- [`JediGuardSide`](../../src/game/jkx/ai/JediTactics.h#L791)
- [`JediLateralCommand`](../../src/game/jkx/ai/JediTactics.h#L823)
- [`JediAttackStrafe`](../../src/game/jkx/ai/JediTactics.h#L842)
- [`JediLockPressChance`](../../src/game/jkx/ai/JediTactics.h#L847)
- [`JediAttackRequest`](../../src/game/jkx/ai/JediTactics.h#L857)
