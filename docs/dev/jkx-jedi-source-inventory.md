# Outcast and JKX Jedi NPC function and variable crosswalk

Source baseline: JKX `7e4bfa8b4`, Outcast single-player OpenJK `260c59c2`. Start here for Luke, Tavion, Desann, Reborn and Shadowtrooper decisions. Use the [saber crosswalk](jkx-saber-source-inventory.md) for shared move execution and contact, the [Force crosswalk](jkx-force-source-inventory.md) for power execution, and the [NPC crosswalk](jkx-npc-source-inventory.md) for inherited orders and perception.

## Decision order

In [`Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603), an active chase jump faces the opponent and returns an attack decision. Otherwise a blocked route can hand the tick to Hunt. On fallthrough, combat timers run before the distance decision. The actor updates enemy memory, checks Grip again because distance can start it, faces, considers evasion, applies movement timers and arbitrates attacks. A distance-phase attack request survives a later hold. These boundaries separate a missing tactical request from a request rejected by movement or saber playback.

## Function crosswalk

The M identifiers correspond to the [saber decision rows](jkx-saber-source-inventory.md#m078). Links below point to the current source definitions. A pairing identifies an owner or a group of cooperating owners. Branch-level evidence is listed separately.

| ID | Outcast SP | JKX owner or helpers | Decision or boundary |
|---|---|---|---|
| <a id="m078"></a>M078 | [`NPC_ShadowTrooper_Precache`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | [`ExportJK2Duelist`](../../src/tools/q3converter/Q3Convert.cpp#L22213), [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385) | Assets are prepared during conversion. Runtime visibility is actor state. |
| <a id="m079"></a>M079 | [`Jedi_PlayBlockedPushSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | [`jkxJedi::PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815) | Push resistance chooses a reaction and plays its associated sound. |
| <a id="m080"></a>M080 | [`Jedi_PlayDeflectSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | [`jkxJedi::PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218) | The actor owns deflection speech and its debounce. |
| <a id="m081"></a>M081 | [`NPC_Jedi_PlayConfusionSound`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | [`jkxJedi::ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242) | Mind-trick resistance includes actor-specific feedback. |
| <a id="m082"></a>M082 | [`Jedi_Cloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182), [`Jedi_Decloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | [`jkxJedi::SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385) | Cloak and decloak share one state-changing method. |
| <a id="m083"></a>M083 | [`Jedi_CheckCloak`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | [`jkxJedi::CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L401) | Eligibility and changing visibility have separate owners. |
| <a id="m084"></a>M084 | [`Jedi_Aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610) | Adjust mutable aggression within the actor’s allowed range. |
| <a id="m085"></a>M085 | [`Jedi_AggressionErosion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | [`JediRoamAggression`](../../src/game/jkx/ai/JediTactics.h#L79), [`jkxJedi::UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1277) | Roaming and post-kill behavior can each lower aggression. |
| <a id="m086"></a>M086 | [`NPC_Jedi_RateNewEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | [`jkxJedi::RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1326) | Rate a newly acquired opponent before ordinary combat. |
| <a id="m087"></a>M087 | [`Jedi_BattleTaunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | [`jkxJedi::BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284) | Chatter and team speech deadlines can suppress a taunt. |
| <a id="m088"></a>M088 | [`Jedi_ClearPathToSpot`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636) | Test whether the direct approach has clearance and support. |
| <a id="m089"></a>M089 | [`NPC_MoveDirClear`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | [`jkxJedi::StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1545), [`jkxJedi::ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636) | Validate an intended step before submitting a native movement goal. |
| <a id="m090"></a>M090 | [`Jedi_HoldPosition`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558), [`Jedi_Move`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577), [`Jedi_Hunt`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | [`jkxJedi::Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466), [`jkxJedi::MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1490), [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877) | A blocked approach may hunt or jump. A successful hunt ends that decision tick. |
| <a id="m091"></a>M091 | [`Jedi_Retreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656), [`Jedi_Advance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641) | Combat distance chooses advance or retreat and delegates the step. |
| <a id="m092"></a>M092 | [`Jedi_Strafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | [`jkxJedi::RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1562), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592) | Choose a lateral order separately from executing it. |
| <a id="m093"></a>M093 | [`Jedi_AdjustSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682), [`Jedi_CheckDecreaseSaberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | [`jkxJedi::AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078), [`jkxJedi::CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2170) | Style selection observes actor restrictions and a change debounce. |
| <a id="m094"></a>M094 | [`Jedi_CombatDistance`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | [`jkxJedi::CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542), [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641) | Distance can request an attack before the final attack decision. |
| <a id="m095"></a>M095 | [`Jedi_SetEnemyInfo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L585), [`jkxJedi::EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595) | Predict the opponent and measure reach in world space. |
| <a id="m096"></a>M096 | [`Jedi_FaceEnemy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | [`jkxJedi::FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435) | Turn toward the opponent unless another action owns facing. |
| <a id="m097"></a>M097 | [`Jedi_DebounceDirectionChanges`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052), [`Jedi_TimersApply`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | [`jkxJedi::TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586), [`jkxJedi::TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641), [`jkxJedi::ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592) | Apply held directions and release a rejected lateral step. |
| <a id="m098"></a>M098 | [`Jedi_CombatTimersUpdate`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | [`jkxJedi::CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511), [`jkxJedi::ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2092), [`jkxJedi::Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610) | Update roam, strafe and saber-event state before distance arbitration. |
| <a id="m099"></a>M099 | [`Jedi_DodgeEvasion`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [`jkxJedi::DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249) | Instant-shot reaction uses the shooter and hit location. |
| <a id="m100"></a>M100 | [`Jedi_CheckFlipEvasions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | [`jkxJedi::EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2619), [`jkxJedi::JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2704), [`JediWallMove`](../../src/game/jkx/ai/JediTactics.h#L744), [`JediButterfly`](../../src/game/jkx/ai/JediTactics.h#L766) | Acrobatics require a legal choice and a clear trajectory. |
| <a id="m101"></a>M101 | [`Jedi_ReCalcParryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | [`jkxJedi::SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565), [`JediReCalcParryTime`](../../src/game/jkx/ai/JediTactics.h#L226) | Choose a delay, then store the actor’s defensive deadlines. |
| <a id="m102"></a>M102 | [`Jedi_QuickReactions`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | [`jkxJedi::QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192) | Rank and actor rules influence reaction eligibility. |
| <a id="m103"></a>M103 | [`Jedi_SaberBusy`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | [`JediSaberBusy`](../../src/game/jkx/ai/JediTactics.h#L515) | Busy-state checks consult the current move and animation. |
| <a id="m104"></a>M104 | [`Jedi_SaberBlockGo`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791), [`Jedi_SaberBlock`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294), [`jkxJedi::ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2201) | Read the incoming blade before choosing a defense. Contact resolution has a different owner. |
| <a id="m105"></a>M105 | [`Jedi_EvasionSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | [`jkxJedi::EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059), [`jkxJedi::SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294) | EvasionSaber uses shootingLightning, throwingSaber and the opponent’s approach direction to choose whichDefense. It can request movement or leave the current action running. |
| <a id="m106"></a>M106 | [`Jedi_FindEnemyInCone`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | [`FindEnemyInCone`](../../src/game/jkx/weapon/SaberMoveController.cpp#L1521) | Candidate selection checks the cone before adopting an opponent. |
| <a id="m107"></a>M107 | [`Jedi_CombatIdle`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | [`jkxJedi::CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336) | Inaction can lead to speech or style decisions. |
| <a id="m108"></a>M108 | [`Jedi_AttackDecide`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | [`jkxJedi::AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917), [`jkxJedi::CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907) | Choose a request. The shared controller determines whether a cut can start. |
| <a id="m109"></a>M109 | [`Jedi_CheckEnemyMovement`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | [`jkxJedi::CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5372) | Respond to enemy movement while other actions constrain attacks. |
| <a id="m110"></a>M110 | [`Jedi_Jump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634), [`Jedi_TryJump`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880), [`Jedi_Jumping`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017), [`Jedi_CheckJumps`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | [`jkxJedi::TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877), [`jkxJedi::JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2673), [`jkxJedi::JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862), [`jkxJedi::ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2999) | [`jkxJedi::Jumping`](../../src/game/jkx/ai/Jedi.cpp#L4697) handles ongoing jump facing. Select a jump, check its native hull trajectory, and maintain pursuit while airborne. |
| <a id="m111"></a>M111 | [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299), [`Jedi_Attack`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959), [`NPC_BSJedi_Default`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | [`jkxJedi::Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603), [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216) | Actor dispatch, pursuit and combat arbitration span several methods. |
| <a id="m112"></a>M112 | [`NPC_Jedi_Pain`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | [`jkxJedi::Pain`](../../src/game/jkx/ai/Jedi.cpp#L813), [`jkxJedi::ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L848), [`jkxJedi::CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L699) | Damage classification, pain animation and subsequent recovery are distinct. |
| <a id="m113"></a>M113 | [`Jedi_CheckDanger`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579), [`Jedi_Patrol`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | [`jkxJedi::CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037), [`jkxJedi::ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216) | An alert can change patrol behavior before an opponent is acquired. |
| <a id="m114"></a>M114 | [`Jedi_CheckAmbushPlayer`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599), [`Jedi_WaitingAmbush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | [`jkxJedi::CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294) | The ambush check owns eligibility while the actor is waiting. |
| <a id="m115"></a>M115 | [`Jedi_Ambush`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | [`jkxJedi::ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L334) | Release a held ceiling pose when the ambush begins. |
| <a id="m116"></a>M116 | [`Jedi_CanPullBackSaber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | [`jkxJedi::RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370), [`jkxJedi::UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4380), [`jkxWeaponSaber::UpdateDroppedHilt`](../../src/game/jkx/weapon/WeaponSaber.cpp#L932) | The Jedi requests recovery of its hilt. Player equipment has a separate input path. |
| <a id="m117"></a>M117 | [`NPC_BSJedi_FollowLeader`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | [`jkxJedi::FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165), [`jkxJedi::FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4705) | A follower may acquire an enemy or jump to its leader. |
| J01 | [`Jedi_ClearTimers`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | [`jkxJedi::Spawn`](../../src/game/jkx/ai/Jedi.cpp#L201), [`JediTimerActive`](../../src/game/jkx/ai/JediTactics.h#L202) | Distributed initialization and expiry checks. Retail explicitly initializes named timers. Missing integer spawn keys read as zero at the normal JKX timer checks. Individual nonzero or negative defaults must be compared at their readers. |
| J02 | [`NPC_BehaviorSet_Jedi`](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467) | [`jkxJedi::ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746) | Retail dispatch distinguishes follow-leader behavior from default Jedi behavior. JKX enters via the native actor and dispatches tactical or inherited behavior there. |

The index includes local DuelTraceEnabled instrumentation. Commented retail experiments such as Jedi_FaceEntity do not establish active requirements. The historical source audit records why tracking and flight branches with no live caller were excluded from active-duel gaps.


## Variable crosswalk

| ID | Outcast state or input | JKX state or consumer | Meaning and lifetime |
|---|---|---|---|
| JV01 | [`NPC->stats.aggression`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L238) | [`aggression`](../../src/game/jkx/ai/Jedi.cpp#L612) | Aggression clamps the actor’s current rating between lowerThreshold and upperThreshold. RateNewEnemy weights healthFraction and currentAggression. Read again for approach, retreat and attacks. |
| JV02 | [`NPCInfo->rank`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L350) | [`npc_rank`](../../src/game/jkx/ai/Jedi.cpp#L217) | Rank classification. The JKX accessor translates authored text to a decision rank. |
| JV03 | [`ps.saberAnimLevel`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L691) | [`saberAnimLevel`](../../src/game/jkx/ai/Jedi.h#L268) | Current style. Actor identity and rank can limit a requested change. |
| JV04 | [`ps.saberEventFlags`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L797) | [`saberEventFlags`](../../src/game/jkx/ai/Jedi.cpp#L2089) | Event bits consumed during combat-timer processing. A flag can influence the next decision after contact. |
| JV05 | [`enemyLastSeenLocation`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L645) | [`enemy.lastKnownPosition`](../../src/game/jkx/ai/Jedi.cpp#L5631) | World-space enemy position. JKX guards the write against locked and unsupported origins. |
| JV06 | [`enemyLastSeenTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4320) | [`enemyLastSeenTime / seenDuelEnemy`](../../src/game/jkx/ai/Jedi.cpp#L5634) | Last sighting in game milliseconds. JKX also tags the opponent by spawn ID for subsequent hunts. |
| JV07 | [`enemy_dest`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | [`enemyDest`](../../src/game/jkx/ai/Jedi.cpp#L5615) | Predicted world-space destination for this decision tick. A routed goal may differ. |
| JV08 | [`ucmd.forwardmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L507) | [`duel_forwardmove`](../../src/game/jkx/ai/Jedi.cpp#L1221) | Signed movement intent. JKX retains the request across decision and native movement ticks. |
| JV09 | [`ucmd.rightmove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L508) | [`duel_rightmove`](../../src/game/jkx/ai/Jedi.cpp#L1872) | Signed lateral input. The pending native step can be rejected by clearance checks. |
| JV10 | [`roamTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L114) | [`roamTime`](../../src/game/jkx/ai/Jedi.cpp#L1303) | Aggression reevaluation. Named game-time deadline. |
| JV11 | [`chatter`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L115) | [`chatter`](../../src/game/jkx/ai/Jedi.cpp#L1353) | Speech eligibility. Named game-time deadline. |
| JV12 | [`strafeLeft`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L116) | [`strafeLeft`](../../src/game/jkx/ai/Jedi.cpp#L1567) | Left strafe duration. Named game-time deadline. |
| JV13 | [`strafeRight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L117) | [`strafeRight`](../../src/game/jkx/ai/Jedi.cpp#L1568) | Right strafe duration. Named game-time deadline. |
| JV14 | [`noStrafe`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L118) | [`noStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1581) | Next strafe eligibility. Named game-time deadline. |
| JV15 | [`walking`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L119) | [`walking`](../../src/game/jkx/ai/Jedi.cpp#L1221) | Walk request duration. Named game-time deadline. |
| JV16 | [`taunting`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L120) | [`taunting`](../../src/game/jkx/ai/Jedi.cpp#L1222) | Taunt movement and attack restrictions. Named game-time deadline. |
| JV17 | [`parryTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L121) | [`parryTime`](../../src/game/jkx/ai/Jedi.cpp#L854) | Guard or counter window. Named game-time deadline. |
| JV18 | [`parryReCalcTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L122) | [`parryReCalcTime`](../../src/game/jkx/ai/Jedi.cpp#L2260) | Next defensive reassessment. Named game-time deadline. |
| JV19 | [`forceJumpChasing`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L123) | [`forceJumpChasing`](../../src/game/jkx/ai/Jedi.cpp#L4698) | Ongoing pursuit jump. Named game-time deadline. |
| JV20 | [`jumpChaseDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L124) | [`jumpChaseDebounce`](../../src/game/jkx/ai/Jedi.cpp#L2894) | Next chase-jump opportunity. Named game-time deadline. |
| JV21 | [`saberLevelDebounce`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L131) | [`saberLevelDebounce`](../../src/game/jkx/ai/Jedi.cpp#L2178) | Next style change. Named game-time deadline. |
| JV22 | [`noRetreat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L132) | [`noRetreat`](../../src/game/jkx/ai/Jedi.cpp#L1707) | Retreat suppression. Named game-time deadline. |
| JV23 | [`attackDelay`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L778) | [`attackDelay`](../../src/game/jkx/ai/Jedi.cpp#L1198) | Attack eligibility. Named game-time deadline. |
| JV24 | [`gloatTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5080) | [`gloatTime`](../../src/game/jkx/ai/Jedi.cpp#L1249) | Post-kill behavior. Named game-time deadline. |
| JV25 | [`noturn`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L134) | [`noturn`](../../src/game/jkx/ai/Jedi.cpp#L5427) | Facing suppression. Named game-time deadline. |
| JV26 | [`ps.saberInFlight`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L217) | [`SaberInFlight()`](../../src/game/jkx/ai/Jedi.cpp#L4254) | Retail flag becomes a derived flight query. Used for attack and hilt-recovery decisions. |
| JV27 | [`ps.saberMove`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L782) | [`saberMoves.Current()`](../../src/game/jkx/ai/Jedi.cpp#L1936) | Current held move belongs to the shared controller. AI reads it when deciding whether a counter is available. |
| JV28 | [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L753) | [`WeaponBusy()`](../../src/game/jkx/ai/Jedi.cpp#L2160) | Related eligibility query. A retail weapon countdown and a JKX busy decision are different representations. |
| JV29 | [`forcePowersActive / FP_GRIP`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L770) | [`gripping`](../../src/game/jkx/ai/Jedi.cpp#L5639) | Grip-specific query sampled after combat distance. Other active powers require their own checks. |
| JV30 | [`NPC_class`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L213) | [`npcClass / npc_class`](../../src/game/jkx/ai/Jedi.cpp#L224) | Actor classification. Named boss overrides can also inspect the entity definition. Rank and saber style remain separate inputs. |
| JV31 | [`lower_threshold`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L236) | [`lowerThreshold`](../../src/game/jkx/ai/Jedi.cpp#L612) | Lower clamp for an aggression change. |
| JV32 | [`upper_threshold`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L236) | [`upperThreshold`](../../src/game/jkx/ai/Jedi.cpp#L613) | Upper clamp for an aggression change. |
| JV33 | [`dirEnemy2Me`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2595) | [`dirEnemyToMe`](../../src/game/jkx/ai/Jedi.cpp#L3076) | Normalized direction from the enemy to this Jedi during the approach test. |
| JV34 | [`whichDefense`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2681) | [`whichDefense`](../../src/game/jkx/ai/Jedi.cpp#L3092) | Local choice used to dispatch or decline a defense. |
| JV35 | [`shooting_lightning`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2599) | [`shootingLightning`](../../src/game/jkx/ai/Jedi.cpp#L3062) | Whether this opponent is casting Lightning. |
| JV36 | [`throwing_saber`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2598) | [`throwingSaber`](../../src/game/jkx/ai/Jedi.cpp#L3063) | Whether the opponent presents an outgoing saber threat. |
| JV37 | [`saberDist`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2699) | [`saberDist`](../../src/game/jkx/ai/Jedi.cpp#L3101) | Distance from the incoming saber to this actor in world units. |

The JKX-only fields [`observedBase / observedTip`](../../src/game/jkx/ai/Jedi.h#L262) cache blade endpoints for threat prediction. [`phaseEnd`](../../src/game/jkx/ai/Jedi.h#L270) belongs to the tactical phase. The shared move controller owns the committed move and its animation boundary. Mapping either deadline to every retail weapon timer would confuse two independent decisions.

The actor’s [`Save`](../../src/game/jkx/ai/Jedi.cpp#L342) and [`Restore`](../../src/game/jkx/ai/Jedi.cpp#L358) serialize the observed attacker and blade endpoints, controller, style, phase and attack deadlines, and counter flag. Restore also asks the controller to restore its lock pose. These are storage relationships, not a save/load test result.

## Names retained for native responsibilities

`FaceDuelOpponent` turns toward an explicit opponent. The inherited `idAI::FaceEnemy()` issues a native facing command and already has callers on this actor. `WeaponBusy` includes tactical animation holds. `SetDefenseTimers` writes several deadlines, while `JediReCalcParryTime` computes a duration. These names keep callers clear about which operation they invoke.

## Actor-specific branches and evidence

The same combat loop can choose different actions for different actors. The [`rear attack check`](../../src/game/jkx/ai/Jedi.cpp#L1805) passes distinct Tavion and Desann flags alongside rank and style. The [`pain defense check`](../../src/game/jkx/ai/Jedi.cpp#L851) passes a Desann override. Shadowtrooper cloaking has its own eligibility check (M083). A Pit fight between Luke and Tavion does not exercise all those branches.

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
- [`Event_PostSpawn`](../../src/game/jkx/ai/Jedi.cpp#L264)
- [`CheckAmbushPlayer`](../../src/game/jkx/ai/Jedi.cpp#L294)
- [`ReleaseCeilingHold`](../../src/game/jkx/ai/Jedi.cpp#L334)
- [`Save`](../../src/game/jkx/ai/Jedi.cpp#L342)
- [`Restore`](../../src/game/jkx/ai/Jedi.cpp#L358)
- [`IsShadowtrooper`](../../src/game/jkx/ai/Jedi.cpp#L381)
- [`SetCloaked`](../../src/game/jkx/ai/Jedi.cpp#L385)
- [`CheckCloak`](../../src/game/jkx/ai/Jedi.cpp#L401)
- [`OnDeath`](../../src/game/jkx/ai/Jedi.cpp#L414)
- [`RejectPhase`](../../src/game/jkx/ai/Jedi.cpp#L456)
- [`StartPhase`](../../src/game/jkx/ai/Jedi.cpp#L463)
- [`StartMove`](../../src/game/jkx/ai/Jedi.cpp#L559)
- [`PredictedEnemyPosition`](../../src/game/jkx/ai/Jedi.cpp#L585)
- [`EnemyDistance`](../../src/game/jkx/ai/Jedi.cpp#L595)
- [`Aggression`](../../src/game/jkx/ai/Jedi.cpp#L610)
- [`InChaseRoll`](../../src/game/jkx/ai/Jedi.cpp#L620)
- [`ProtectedPainLegs`](../../src/game/jkx/ai/Jedi.cpp#L628)
- [`HasProtectedPainPose`](../../src/game/jkx/ai/Jedi.cpp#L682)
- [`CheckPainActions`](../../src/game/jkx/ai/Jedi.cpp#L699)
- [`PainOnLegsOnly`](../../src/game/jkx/ai/Jedi.cpp#L704)
- [`PlayParryKnockdown`](../../src/game/jkx/ai/Jedi.cpp#L710)
- [`PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp#L730)
- [`Damage`](../../src/game/jkx/ai/Jedi.cpp#L768)
- [`AreAllies`](../../src/game/jkx/ai/Jedi.cpp#L774)
- [`ReceivesAlliedHit`](../../src/game/jkx/ai/Jedi.cpp#L784)
- [`AlliedSplashDamage`](../../src/game/jkx/ai/Jedi.cpp#L789)
- [`AdjustHealthByDamage`](../../src/game/jkx/ai/Jedi.cpp#L794)
- [`DamageFrom`](../../src/game/jkx/ai/Jedi.cpp#L801)
- [`Pain`](../../src/game/jkx/ai/Jedi.cpp#L813)
- [`PlayPainSound`](../../src/game/jkx/ai/Jedi.cpp#L828)
- [`ReactToPainSource`](../../src/game/jkx/ai/Jedi.cpp#L848)
- [`ReadLitThrow`](../../src/game/jkx/ai/Jedi.cpp#L1019)
- [`CheckForEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1037)
- [`FindFollowerEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1165)
- [`SaberThrowButton`](../../src/game/jkx/ai/Jedi.cpp#L1208)
- [`ReconsiderEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1216)
- [`RecordOpponentDeath`](../../src/game/jkx/ai/Jedi.cpp#L1240)
- [`BehaviorInterval`](../../src/game/jkx/ai/Jedi.cpp#L1252)
- [`VictorySpeech`](../../src/game/jkx/ai/Jedi.cpp#L1256)
- [`UpdateGloat`](../../src/game/jkx/ai/Jedi.cpp#L1277)
- [`RateNewEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1326)
- [`ApplySpecialMoveDelta`](../../src/game/jkx/ai/Jedi.cpp#L1356)
- [`RearAttackWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L1416)
- [`FaceDuelOpponent`](../../src/game/jkx/ai/Jedi.cpp#L1435)
- [`CanMove`](../../src/game/jkx/ai/Jedi.cpp#L1444)
- [`UpdateSpinFlip`](../../src/game/jkx/ai/Jedi.cpp#L1451)
- [`HoldingStrongGrip`](../../src/game/jkx/ai/Jedi.cpp#L1481)
- [`CanTurn`](../../src/game/jkx/ai/Jedi.cpp#L1486)
- [`MoveToEnemy`](../../src/game/jkx/ai/Jedi.cpp#L1490)
- [`UpdateRunStatus`](../../src/game/jkx/ai/Jedi.cpp#L1505)
- [`Rank`](../../src/game/jkx/ai/Jedi.cpp#L1531)
- [`StrafeDestination`](../../src/game/jkx/ai/Jedi.cpp#L1545)
- [`RequestStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1562)
- [`ApplyStrafe`](../../src/game/jkx/ai/Jedi.cpp#L1592)
- [`TryFootwork`](../../src/game/jkx/ai/Jedi.cpp#L1641)
- [`AttackForEnemyPos`](../../src/game/jkx/ai/Jedi.cpp#L1785)
- [`SaberAttackFromQuad`](../../src/game/jkx/ai/Jedi.cpp#L1857)
- [`SaberAttackForMovement`](../../src/game/jkx/ai/Jedi.cpp#L1868)
- [`CanCounter`](../../src/game/jkx/ai/Jedi.cpp#L1907)
- [`AttackDecide`](../../src/game/jkx/ai/Jedi.cpp#L1917)
- [`ChooseFlipAttack`](../../src/game/jkx/ai/Jedi.cpp#L1943)
- [`CanFlipOver`](../../src/game/jkx/ai/Jedi.cpp#L1964)
- [`CanStrongJump`](../../src/game/jkx/ai/Jedi.cpp#L1988)
- [`ControlledSaber`](../../src/game/jkx/ai/Jedi.cpp#L2000)
- [`TryAttack`](../../src/game/jkx/ai/Jedi.cpp#L2019)
- [`FixedSaberStyle`](../../src/game/jkx/ai/Jedi.cpp#L2067)
- [`AdjustSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2078)
- [`RecordSaberEvent`](../../src/game/jkx/ai/Jedi.cpp#L2088)
- [`ConsumeSaberEvents`](../../src/game/jkx/ai/Jedi.cpp#L2092)
- [`WeaponBusy`](../../src/game/jkx/ai/Jedi.cpp#L2162)
- [`CheckDecreaseSaberAnimLevel`](../../src/game/jkx/ai/Jedi.cpp#L2170)
- [`QuickReactions`](../../src/game/jkx/ai/Jedi.cpp#L2192)
- [`ReadIncomingSwing`](../../src/game/jkx/ai/Jedi.cpp#L2201)
- [`SpecialOnlySaberPose`](../../src/game/jkx/ai/Jedi.cpp#L2275)
- [`SpecialAttackPose`](../../src/game/jkx/ai/Jedi.cpp#L2282)
- [`SaberBlockGo`](../../src/game/jkx/ai/Jedi.cpp#L2294)
- [`SaberBlockAt`](../../src/game/jkx/ai/Jedi.cpp#L2335)
- [`SetDefenseTimers`](../../src/game/jkx/ai/Jedi.cpp#L2565)
- [`EvasionJumpClear`](../../src/game/jkx/ai/Jedi.cpp#L2619)
- [`JumpTrajectoryClear`](../../src/game/jkx/ai/Jedi.cpp#L2673)
- [`JumpOffRunningWall`](../../src/game/jkx/ai/Jedi.cpp#L2704)
- [`PlayJumpTakeoff`](../../src/game/jkx/ai/Jedi.cpp#L2760)
- [`JumpOffGroundActor`](../../src/game/jkx/ai/Jedi.cpp#L2790)
- [`JumpFromSupport`](../../src/game/jkx/ai/Jedi.cpp#L2836)
- [`JumpWithClearance`](../../src/game/jkx/ai/Jedi.cpp#L2862)
- [`ApplyJumpCommand`](../../src/game/jkx/ai/Jedi.cpp#L2999)
- [`LockInput`](../../src/game/jkx/ai/Jedi.cpp#L3036)
- [`PushLockOpponent`](../../src/game/jkx/ai/Jedi.cpp#L3045)
- [`RequestEvasionPush`](../../src/game/jkx/ai/Jedi.cpp#L3050)
- [`EvasionSaber`](../../src/game/jkx/ai/Jedi.cpp#L3059)
- [`CanGuardHeldBlade`](../../src/game/jkx/ai/Jedi.cpp#L3178)
- [`PlayBladeReaction`](../../src/game/jkx/ai/Jedi.cpp#L3187)
- [`TrySaberMeleeParry`](../../src/game/jkx/ai/Jedi.cpp#L3201)
- [`DodgeEvasion`](../../src/game/jkx/ai/Jedi.cpp#L3249)
- [`SaberStartMissileBlockCheck`](../../src/game/jkx/ai/Jedi.cpp#L3332)
- [`TrySaberBoltParry`](../../src/game/jkx/ai/Jedi.cpp#L3390)
- [`UpdatePhase`](../../src/game/jkx/ai/Jedi.cpp#L3446)
- [`ForceTrace`](../../src/game/jkx/ai/Jedi.cpp#L3494)
- [`TryForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3505)
- [`ResistLightning`](../../src/game/jkx/ai/Jedi.cpp#L3616)
- [`ResistPoseUsesBothChannels`](../../src/game/jkx/ai/Jedi.cpp#L3630)
- [`RepelGrip`](../../src/game/jkx/ai/Jedi.cpp#L3635)
- [`PushGripCaster`](../../src/game/jkx/ai/Jedi.cpp#L3648)
- [`BreakGrip`](../../src/game/jkx/ai/Jedi.cpp#L3655)
- [`HoldForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3673)
- [`PlayerResistsThrow`](../../src/game/jkx/ai/Jedi.cpp#L3692)
- [`ResistJediThrow`](../../src/game/jkx/ai/Jedi.cpp#L3751)
- [`PlayThrowResistance`](../../src/game/jkx/ai/Jedi.cpp#L3815)
- [`ReactToProtectedThrowTargets`](../../src/game/jkx/ai/Jedi.cpp#L3866)
- [`ReceiveForceThrow`](../../src/game/jkx/ai/Jedi.cpp#L3879)
- [`ApplyThrowVelocity`](../../src/game/jkx/ai/Jedi.cpp#L3893)
- [`StartForcePower`](../../src/game/jkx/ai/Jedi.cpp#L3948)
- [`ReleaseGripTarget`](../../src/game/jkx/ai/Jedi.cpp#L4080)
- [`EndForceChannel`](../../src/game/jkx/ai/Jedi.cpp#L4096)
- [`UpdateForcePower`](../../src/game/jkx/ai/Jedi.cpp#L4132)
- [`TransferHeldHilt`](../../src/game/jkx/ai/Jedi.cpp#L4237)
- [`SaberInFlight`](../../src/game/jkx/ai/Jedi.cpp#L4256)
- [`ClearThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4260)
- [`SlapsThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4286)
- [`KnocksAwayFlyingBlade`](../../src/game/jkx/ai/Jedi.cpp#L4298)
- [`KnockAwayThrow`](../../src/game/jkx/ai/Jedi.cpp#L4309)
- [`DeflectThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4316)
- [`LoseHeldSaber`](../../src/game/jkx/ai/Jedi.cpp#L4329)
- [`DropThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4349)
- [`RequestsHiltPickup`](../../src/game/jkx/ai/Jedi.cpp#L4370)
- [`UpdateDroppedHilt`](../../src/game/jkx/ai/Jedi.cpp#L4380)
- [`ThrowViewAngles`](../../src/game/jkx/ai/Jedi.cpp#L4432)
- [`ThrownSaberAim`](../../src/game/jkx/ai/Jedi.cpp#L4441)
- [`UpdateThrownSaber`](../../src/game/jkx/ai/Jedi.cpp#L4445)
- [`PresentThrownHilt`](../../src/game/jkx/ai/Jedi.cpp#L4594)
- [`ClearPathToSpot`](../../src/game/jkx/ai/Jedi.cpp#L4636)
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4669)
- [`FaceChaseGoal`](../../src/game/jkx/ai/Jedi.cpp#L4672)
- [`Jumping`](../../src/game/jkx/ai/Jedi.cpp#L4697)
- [`FollowLeaderJump`](../../src/game/jkx/ai/Jedi.cpp#L4705)
- [`ApplyChaseCommand`](../../src/game/jkx/ai/Jedi.cpp#L4796)
- [`ChaseWallLanding`](../../src/game/jkx/ai/Jedi.cpp#L4804)
- [`PreferredChaseArc`](../../src/game/jkx/ai/Jedi.cpp#L4832)
- [`TryJumpChase`](../../src/game/jkx/ai/Jedi.cpp#L4877)
- [`ReadBladeSocket`](../../src/game/jkx/ai/Jedi.cpp#L5079)
- [`MaxBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5096)
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5100)
- [`ReadBlade`](../../src/game/jkx/ai/Jedi.cpp#L5101)
- [`PresentBlade`](../../src/game/jkx/ai/Jedi.cpp#L5113)
- [`CurrentBladeLength`](../../src/game/jkx/ai/Jedi.cpp#L5125)
- [`UpdateBladeTravel`](../../src/game/jkx/ai/Jedi.cpp#L5130)
- [`UpdateBlade`](../../src/game/jkx/ai/Jedi.cpp#L5153)
- [`PlayDeflectSound`](../../src/game/jkx/ai/Jedi.cpp#L5218)
- [`PlayLockPushedVoice`](../../src/game/jkx/ai/Jedi.cpp#L5231)
- [`ResistMindTrick`](../../src/game/jkx/ai/Jedi.cpp#L5242)
- [`PursuitSpeech`](../../src/game/jkx/ai/Jedi.cpp#L5261)
- [`BattleTaunt`](../../src/game/jkx/ai/Jedi.cpp#L5284)
- [`PlayBladeSwitchSound`](../../src/game/jkx/ai/Jedi.cpp#L5309)
- [`IgniteBlade`](../../src/game/jkx/ai/Jedi.cpp#L5324)
- [`CombatIdle`](../../src/game/jkx/ai/Jedi.cpp#L5336)
- [`CheckEnemyMovement`](../../src/game/jkx/ai/Jedi.cpp#L5372)
- [`Hunt`](../../src/game/jkx/ai/Jedi.cpp#L5466)
- [`CombatTimersUpdate`](../../src/game/jkx/ai/Jedi.cpp#L5511)
- [`CombatDistance`](../../src/game/jkx/ai/Jedi.cpp#L5542)
- [`TimersApply`](../../src/game/jkx/ai/Jedi.cpp#L5586)
- [`Combat`](../../src/game/jkx/ai/Jedi.cpp#L5603)
- [`UpdateWallRun`](../../src/game/jkx/ai/Jedi.cpp#L5696)
- [`ThinkNPC`](../../src/game/jkx/ai/Jedi.cpp#L5746)
- [`GetWatchPoint`](../../src/game/jkx/ai/Jedi.cpp#L6220)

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

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| JX01 | [`NPC_ChoosePainAnimation`](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) | [`jkxJedi::PlaySaberPain`](../../src/game/jkx/ai/Jedi.cpp#L730), [`idDeclModelDef::LoadAnimationLibrary`](../../src/game/anim/Anim_Blend.cpp#L3065), [`idDeclModelDef::HasAnim`](../../src/game/anim/Anim_Blend.cpp#L3497), [`idDeclModelDef::GetSpecificAnim`](../../src/game/anim/Anim_Blend.cpp#L3537) | The JK2 duelist picks BOTH_PAIN2 or BOTH_PAIN3. Appending library animations without indexing left both lookup paths blind. The bridge run used pain at 1680 ms for 600 ms. After indexing, Luke bound BOTH_PAIN3 at 2336 ms through 3286 ms and BOTH_PAIN2 at 5392 ms through 6342 ms. The timestamps are separate runs. This verifies availability and duration, not a particular combat outcome. |

## Academy comparison

Outcast [`Jedi_Combat`](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) and Academy [`Jedi_Combat`](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798). Unresolved for staff and dual wielding. The existing duel fixtures establish single saber behavior only. Source review only.

<!-- variants -->
## Decision ownership

See [ownership rules and totals](jkx-parity.md#decision-ownership). Follow each responsibility to its source and evidence. A dash indicates exclusion.

| Responsibility | JK2SP | JK2MP | JK3SP | JK3MP |
|---|---|---|---|---|
| [jedi.aggression](jkx-parity.md#jediaggression) | JKX | — | Unresolved | Unresolved |
| [jedi.ambush-drop](jkx-parity.md#jediambush-drop) | JKX | — | Unresolved | Unresolved |
| [jedi.ambush-watch](jkx-parity.md#jediambush-watch) | JKX | — | Unresolved | Unresolved |
| [jedi.attack](jkx-parity.md#jediattack) | JKX | — | Unresolved | Unresolved |
| [jedi.block-choice](jkx-parity.md#jediblock-choice) | JKX | — | Unresolved | Unresolved |
| [jedi.busy](jkx-parity.md#jedibusy) | JKX | — | Unresolved | Unresolved |
| [jedi.clear-path](jkx-parity.md#jediclear-path) | JKX | — | Unresolved | Unresolved |
| [jedi.cloak](jkx-parity.md#jedicloak) | JKX | — | Unresolved | Unresolved |
| [jedi.combat-order](jkx-parity.md#jedicombat-order) | JKX | — | Unresolved | Unresolved |
| [jedi.cone](jkx-parity.md#jedicone) | JKX | — | Unresolved | Unresolved |
| [jedi.confusion-cue](jkx-parity.md#jediconfusion-cue) | JKX | — | Unresolved | Unresolved |
| [jedi.deflect-cue](jkx-parity.md#jedideflect-cue) | JKX | — | Unresolved | Unresolved |
| [jedi.direction](jkx-parity.md#jedidirection) | JKX | — | Unresolved | Unresolved |
| [jedi.distance](jkx-parity.md#jedidistance) | JKX | — | Unresolved | Unresolved |
| [jedi.dodge](jkx-parity.md#jedidodge) | JKX | Unresolved | Unresolved | Unresolved |
| [jedi.enemy-motion](jkx-parity.md#jedienemy-motion) | JKX | — | Unresolved | Unresolved |
| [jedi.enemy-rating](jkx-parity.md#jedienemy-rating) | JKX | — | Unresolved | Unresolved |
| [jedi.erosion](jkx-parity.md#jedierosion) | JKX | — | Unresolved | Unresolved |
| [jedi.evade](jkx-parity.md#jedievade) | JKX | — | Unresolved | Unresolved |
| [jedi.facing](jkx-parity.md#jedifacing) | JKX | — | Unresolved | Unresolved |
| [jedi.flip-clearance](jkx-parity.md#jediflip-clearance) | JKX | — | Unresolved | Unresolved |
| [jedi.follow](jkx-parity.md#jedifollow) | JKX | — | Unresolved | Unresolved |
| [jedi.hilt-pursuit](jkx-parity.md#jedihilt-pursuit) | JKX | — | Unresolved | Unresolved |
| [jedi.hunt](jkx-parity.md#jedihunt) | JKX | — | Unresolved | Unresolved |
| [jedi.idle](jkx-parity.md#jediidle) | JKX | — | Unresolved | Unresolved |
| [jedi.pain](jkx-parity.md#jedipain) | JKX | — | Unresolved | Unresolved |
| [jedi.parry-delay](jkx-parity.md#jediparry-delay) | JKX | — | Unresolved | Unresolved |
| [jedi.patrol](jkx-parity.md#jedipatrol) | JKX | — | Unresolved | Unresolved |
| [jedi.prediction](jkx-parity.md#jediprediction) | JKX | — | Unresolved | Unresolved |
| [jedi.quick-reaction](jkx-parity.md#jediquick-reaction) | JKX | — | Unresolved | Unresolved |
| [jedi.resistance-cue](jkx-parity.md#jediresistance-cue) | JKX | — | Unresolved | Unresolved |
| [jedi.shadow-assets](jkx-parity.md#jedishadow-assets) | JKX | — | Unresolved | Unresolved |
| [jedi.spawn](jkx-parity.md#jedispawn) | Unresolved | — | Unresolved | Unresolved |
| [jedi.step](jkx-parity.md#jedistep) | JKX | — | Unresolved | Unresolved |
| [jedi.strafe](jkx-parity.md#jedistrafe) | JKX | — | Unresolved | Unresolved |
| [jedi.style](jkx-parity.md#jedistyle) | JKX | — | Unresolved | Unresolved |
| [jedi.taunt](jkx-parity.md#jeditaunt) | JKX | — | Unresolved | Unresolved |
| [jedi.timers](jkx-parity.md#jeditimers) | JKX | — | Unresolved | Unresolved |

### Academy ownership planning

Unlisted applicable plans remain undecided. Forecasts add no coverage.

## Four-way source candidates

Exact leaf names from citations, entry points and four-way matches. Body compares retail tokens across populated columns only. The JKX column includes resident SDK definitions. A dash means no same-name hit. Read the ownership findings above for split functions. All candidates remain unresolved unless reviewed explicitly. See [mode findings](jkx-mp-parity.md).

| Function | JK2SP | JK2MP | JK3SP | JK3MP | JKX / SDK | Body |
|---|---|---|---|---|---|---|
| `DuelTraceEnabled` | [AI_Jedi.cpp L30](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L30) | - | - | - | - | unresolved |
| `Jedi_AdjustSaberAnimLevel` | [AI_Jedi.cpp L682](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L682) | - | [AI_Jedi.cpp L1147](../../references/OpenJK/code/game/AI_Jedi.cpp#L1147) | [NPC_AI_Jedi.c L1331](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1331) | - | different tokens |
| `Jedi_Advance` | [AI_Jedi.cpp L668](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L668) | - | [AI_Jedi.cpp L1129](../../references/OpenJK/code/game/AI_Jedi.cpp#L1129) | [NPC_AI_Jedi.c L1316](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1316) | - | different tokens |
| `Jedi_Aggression` | [AI_Jedi.cpp L234](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L234) | - | [AI_Jedi.cpp L638](../../references/OpenJK/code/game/AI_Jedi.cpp#L638) | [NPC_AI_Jedi.c L868](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L868) | - | different tokens |
| `Jedi_AggressionErosion` | [AI_Jedi.cpp L271](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L271) | - | [AI_Jedi.cpp L675](../../references/OpenJK/code/game/AI_Jedi.cpp#L675) | [NPC_AI_Jedi.c L905](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L905) | - | different tokens |
| `Jedi_Ambush` | [AI_Jedi.cpp L4666](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4666) | - | [AI_Jedi.cpp L6247](../../references/OpenJK/code/game/AI_Jedi.cpp#L6247) | [NPC_AI_Jedi.c L5516](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5516) | - | different tokens |
| `Jedi_Attack` | [AI_Jedi.cpp L4959](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4959) | - | [AI_Jedi.cpp L6585](../../references/OpenJK/code/game/AI_Jedi.cpp#L6585) | [NPC_AI_Jedi.c L5814](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5814) | - | different tokens |
| `Jedi_AttackDecide` | [AI_Jedi.cpp L3500](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3500) | - | [AI_Jedi.cpp L5252](../../references/OpenJK/code/game/AI_Jedi.cpp#L5252) | [NPC_AI_Jedi.c L4289](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4289) | - | different tokens |
| `Jedi_BattleTaunt` | [AI_Jedi.cpp L339](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L339) | - | [AI_Jedi.cpp L754](../../references/OpenJK/code/game/AI_Jedi.cpp#L754) | [NPC_AI_Jedi.c L985](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L985) | - | different tokens |
| `Jedi_CanPullBackSaber` | [AI_Jedi.cpp L4845](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4845) | - | [AI_Jedi.cpp L6439](../../references/OpenJK/code/game/AI_Jedi.cpp#L6439) | [NPC_AI_Jedi.c L5699](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5699) | - | different tokens |
| `Jedi_CheckAmbushPlayer` | [AI_Jedi.cpp L4599](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4599) | - | [AI_Jedi.cpp L6180](../../references/OpenJK/code/game/AI_Jedi.cpp#L6180) | [NPC_AI_Jedi.c L5434](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5434) | - | different tokens |
| `Jedi_CheckCloak` | [AI_Jedi.cpp L211](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L211) | - | [AI_Jedi.cpp L607](../../references/OpenJK/code/game/AI_Jedi.cpp#L607) | [NPC_AI_Jedi.c L840](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L840) | - | different tokens |
| `Jedi_CheckDanger` | [AI_Jedi.cpp L4579](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4579) | - | [AI_Jedi.cpp L6160](../../references/OpenJK/code/game/AI_Jedi.cpp#L6160) | [NPC_AI_Jedi.c L5414](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5414) | - | different tokens |
| `Jedi_CheckDecreaseSaberAnimLevel` | [AI_Jedi.cpp L751](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L751) | - | [AI_Jedi.cpp L1233](../../references/OpenJK/code/game/AI_Jedi.cpp#L1233) | [NPC_AI_Jedi.c L1400](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1400) | - | different tokens |
| `Jedi_CheckEnemyMovement` | [AI_Jedi.cpp L4066](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4066) | - | [AI_Jedi.cpp L5419](../../references/OpenJK/code/game/AI_Jedi.cpp#L5419) | [NPC_AI_Jedi.c L4889](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4889) | - | different tokens |
| `Jedi_CheckFlipEvasions` | [AI_Jedi.cpp L1370](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1370) | - | [AI_Jedi.cpp L2313](../../references/OpenJK/code/game/AI_Jedi.cpp#L2313) | [NPC_AI_Jedi.c L1952](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1952) | - | different tokens |
| `Jedi_CheckJumps` | [AI_Jedi.cpp L4186](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4186) | - | [AI_Jedi.cpp L5568](../../references/OpenJK/code/game/AI_Jedi.cpp#L5568) | [NPC_AI_Jedi.c L5010](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5010) | - | different tokens |
| `Jedi_ClearPathToSpot` | [AI_Jedi.cpp L379](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L379) | - | [AI_Jedi.cpp L812](../../references/OpenJK/code/game/AI_Jedi.cpp#L812) | [NPC_AI_Jedi.c L1025](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1025) | - | different tokens |
| `Jedi_ClearTimers` | [AI_Jedi.cpp L112](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L112) | - | [AI_Jedi.cpp L129](../../references/OpenJK/code/game/AI_Jedi.cpp#L129) | [NPC_AI_Jedi.c L115](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L115) | - | different tokens |
| `Jedi_Cloak` | [AI_Jedi.cpp L182](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L182) | - | [AI_Jedi.cpp L578](../../references/OpenJK/code/game/AI_Jedi.cpp#L578) | [NPC_AI_Jedi.c L804](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L804) | - | different tokens |
| `Jedi_Combat` | [AI_Jedi.cpp L4299](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4299) | - | [AI_Jedi.cpp L5798](../../references/OpenJK/code/game/AI_Jedi.cpp#L5798) | [NPC_AI_Jedi.c L5123](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5123) | - | different tokens |
| `Jedi_CombatDistance` | [AI_Jedi.cpp L768](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L768) | - | [AI_Jedi.cpp L1351](../../references/OpenJK/code/game/AI_Jedi.cpp#L1351) | [NPC_AI_Jedi.c L1418](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1418) | - | different tokens |
| `Jedi_CombatIdle` | [AI_Jedi.cpp L3437](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3437) | - | [AI_Jedi.cpp L5176](../../references/OpenJK/code/game/AI_Jedi.cpp#L5176) | [NPC_AI_Jedi.c L4225](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4225) | - | different tokens |
| `Jedi_CombatTimersUpdate` | [AI_Jedi.cpp L3237](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3237) | - | [AI_Jedi.cpp L4967](../../references/OpenJK/code/game/AI_Jedi.cpp#L4967) | [NPC_AI_Jedi.c L4012](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4012) | - | different tokens |
| `Jedi_DebounceDirectionChanges` | [AI_Jedi.cpp L3052](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3052) | - | [AI_Jedi.cpp L4728](../../references/OpenJK/code/game/AI_Jedi.cpp#L4728) | [NPC_AI_Jedi.c L3821](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3821) | - | different tokens |
| `Jedi_Decloak` | [AI_Jedi.cpp L197](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L197) | - | [AI_Jedi.cpp L593](../../references/OpenJK/code/game/AI_Jedi.cpp#L593) | [NPC_AI_Jedi.c L823](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L823) | - | different tokens |
| `Jedi_DodgeEvasion` | [AI_Jedi.cpp L1188](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1188) | [w_force.c L4818](../../.tmp/references/Jedi-Outcast/CODE-mp/game/w_force.c#L4818) | [AI_Jedi.cpp L2092](../../references/OpenJK/code/game/AI_Jedi.cpp#L2092) | [w_force.c L5490](../../references/OpenJK/codemp/game/w_force.c#L5490) | - | different tokens |
| `Jedi_EvasionSaber` | [AI_Jedi.cpp L2593](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2593) | - | [AI_Jedi.cpp L4117](../../references/OpenJK/code/game/AI_Jedi.cpp#L4117) | [NPC_AI_Jedi.c L3325](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3325) | - | different tokens |
| `Jedi_FaceEnemy` | [AI_Jedi.cpp L2998](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2998) | - | [AI_Jedi.cpp L4639](../../references/OpenJK/code/game/AI_Jedi.cpp#L4639) | [NPC_AI_Jedi.c L3744](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3744) | - | different tokens |
| `Jedi_FindEnemyInCone` | [AI_Jedi.cpp L2888](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2888) | - | [AI_Jedi.cpp L4470](../../references/OpenJK/code/game/AI_Jedi.cpp#L4470) | [NPC_AI_Jedi.c L3631](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3631) | - | different tokens |
| `Jedi_HoldPosition` | [AI_Jedi.cpp L558](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L558) | - | [AI_Jedi.cpp L991](../../references/OpenJK/code/game/AI_Jedi.cpp#L991) | [NPC_AI_Jedi.c L1204](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1204) | - | different tokens |
| `Jedi_Hunt` | [AI_Jedi.cpp L609](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L609) | - | [AI_Jedi.cpp L1034](../../references/OpenJK/code/game/AI_Jedi.cpp#L1034) | [NPC_AI_Jedi.c L1257](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1257) | - | different tokens |
| `Jedi_Jump` | [AI_Jedi.cpp L3634](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3634) | - | - | [NPC_AI_Jedi.c L4445](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4445) | - | different tokens |
| `Jedi_Jumping` | [AI_Jedi.cpp L4017](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4017) | - | - | [NPC_AI_Jedi.c L4839](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4839) | - | different tokens |
| `Jedi_Move` | [AI_Jedi.cpp L577](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L577) | - | [AI_Jedi.cpp L1010](../../references/OpenJK/code/game/AI_Jedi.cpp#L1010) | [NPC_AI_Jedi.c L1223](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1223) | - | different tokens |
| `Jedi_Patrol` | [AI_Jedi.cpp L4691](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4691) | - | [AI_Jedi.cpp L6276](../../references/OpenJK/code/game/AI_Jedi.cpp#L6276) | [NPC_AI_Jedi.c L5544](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5544) | - | different tokens |
| `Jedi_PlayBlockedPushSound` | [AI_Jedi.cpp L137](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L137) | - | [AI_Jedi.cpp L173](../../references/OpenJK/code/game/AI_Jedi.cpp#L173) | [NPC_AI_Jedi.c L142](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L142) | - | different tokens |
| `Jedi_PlayDeflectSound` | [AI_Jedi.cpp L150](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L150) | - | [AI_Jedi.cpp L186](../../references/OpenJK/code/game/AI_Jedi.cpp#L186) | [NPC_AI_Jedi.c L155](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L155) | - | different tokens |
| `Jedi_QuickReactions` | [AI_Jedi.cpp L1749](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1749) | - | [AI_Jedi.cpp L2800](../../references/OpenJK/code/game/AI_Jedi.cpp#L2800) | [NPC_AI_Jedi.c L2412](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2412) | - | different tokens |
| `Jedi_ReCalcParryTime` | [AI_Jedi.cpp L1611](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1611) | - | [AI_Jedi.cpp L2645](../../references/OpenJK/code/game/AI_Jedi.cpp#L2645) | [NPC_AI_Jedi.c L2278](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2278) | - | different tokens |
| `Jedi_Retreat` | [AI_Jedi.cpp L656](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L656) | - | [AI_Jedi.cpp L1117](../../references/OpenJK/code/game/AI_Jedi.cpp#L1117) | [NPC_AI_Jedi.c L1304](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1304) | - | different tokens |
| `Jedi_SaberBlock` | [AI_Jedi.cpp L2369](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2369) | - | [AI_Jedi.cpp L3839](../../references/OpenJK/code/game/AI_Jedi.cpp#L3839) | [NPC_AI_Jedi.c L3088](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3088) | - | different tokens |
| `Jedi_SaberBlockGo` | [AI_Jedi.cpp L1791](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1791) | - | [AI_Jedi.cpp L2948](../../references/OpenJK/code/game/AI_Jedi.cpp#L2948) | [NPC_AI_Jedi.c L2454](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2454) | - | different tokens |
| `Jedi_SaberBusy` | [AI_Jedi.cpp L1761](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1761) | - | [AI_Jedi.cpp L2812](../../references/OpenJK/code/game/AI_Jedi.cpp#L2812) | [NPC_AI_Jedi.c L2424](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L2424) | - | different tokens |
| `Jedi_SetEnemyInfo` | [AI_Jedi.cpp L2965](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L2965) | - | [AI_Jedi.cpp L4547](../../references/OpenJK/code/game/AI_Jedi.cpp#L4547) | [NPC_AI_Jedi.c L3708](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3708) | - | different tokens |
| `Jedi_Strafe` | [AI_Jedi.cpp L1098](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L1098) | - | [AI_Jedi.cpp L1998](../../references/OpenJK/code/game/AI_Jedi.cpp#L1998) | [NPC_AI_Jedi.c L1855](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1855) | - | different tokens |
| `Jedi_TimersApply` | [AI_Jedi.cpp L3183](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3183) | - | [AI_Jedi.cpp L4907](../../references/OpenJK/code/game/AI_Jedi.cpp#L4907) | [NPC_AI_Jedi.c L3952](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L3952) | - | different tokens |
| `Jedi_TryJump` | [AI_Jedi.cpp L3880](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L3880) | - | - | [NPC_AI_Jedi.c L4691](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L4691) | - | different tokens |
| `Jedi_WaitingAmbush` | [AI_Jedi.cpp L4677](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4677) | - | [AI_Jedi.cpp L6262](../../references/OpenJK/code/game/AI_Jedi.cpp#L6262) | [NPC_AI_Jedi.c L5530](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5530) | - | same tokens |
| `NPC_BSJedi_Default` | [AI_Jedi.cpp L5231](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L5231) | - | [AI_Jedi.cpp L7602](../../references/OpenJK/code/game/AI_Jedi.cpp#L7602) | [NPC_AI_Jedi.c L6267](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L6267) | - | different tokens |
| `NPC_BSJedi_FollowLeader` | [AI_Jedi.cpp L4872](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4872) | - | [AI_Jedi.cpp L6467](../../references/OpenJK/code/game/AI_Jedi.cpp#L6467) | [NPC_AI_Jedi.c L5727](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5727) | - | different tokens |
| `NPC_BehaviorSet_Jedi` | [NPC.cpp L1467](../../references/OpenJK/codeJK2/game/NPC.cpp#L1467) | - | [NPC.cpp L1583](../../references/OpenJK/code/game/NPC.cpp#L1583) | [NPC.c L1142](../../references/OpenJK/codemp/game/NPC.c#L1142) | - | different tokens |
| `NPC_ChoosePainAnimation` | [NPC_reactions.cpp L219](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp#L219) | - | [NPC_reactions.cpp L217](../../references/OpenJK/code/game/NPC_reactions.cpp#L217) | [NPC_reactions.c L221](../../references/OpenJK/codemp/game/NPC_reactions.c#L221) | - | different tokens |
| `NPC_Jedi_Pain` | [AI_Jedi.cpp L4498](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L4498) | - | [AI_Jedi.cpp L6024](../../references/OpenJK/code/game/AI_Jedi.cpp#L6024) | [NPC_AI_Jedi.c L5326](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L5326) | - | different tokens |
| `NPC_Jedi_PlayConfusionSound` | [AI_Jedi.cpp L163](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L163) | - | [AI_Jedi.cpp L199](../../references/OpenJK/code/game/AI_Jedi.cpp#L199) | [NPC_AI_Jedi.c L168](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L168) | - | different tokens |
| `NPC_Jedi_RateNewEnemy` | [AI_Jedi.cpp L296](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L296) | - | [AI_Jedi.cpp L689](../../references/OpenJK/code/game/AI_Jedi.cpp#L689) | [NPC_AI_Jedi.c L919](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L919) | - | different tokens |
| `NPC_MoveDirClear` | [AI_Jedi.cpp L437](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L437) | - | [AI_Jedi.cpp L870](../../references/OpenJK/code/game/AI_Jedi.cpp#L870) | [NPC_AI_Jedi.c L1083](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L1083) | - | different tokens |
| `NPC_ShadowTrooper_Precache` | [AI_Jedi.cpp L105](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp#L105) | - | [AI_Jedi.cpp L116](../../references/OpenJK/code/game/AI_Jedi.cpp#L116) | [NPC_AI_Jedi.c L108](../../references/OpenJK/codemp/game/NPC_AI_Jedi.c#L108) | - | different tokens |
