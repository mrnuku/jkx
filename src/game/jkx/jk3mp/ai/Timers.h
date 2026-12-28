// Copyright (C) 2026 JKX
#pragma once

#include "../../gamesys/Timer.h"
#include "../../../mp/match/MatchDeadline.h"

namespace jkx {
// Arena NPCs can change behavior without changing class. A disarmed Jedi
// still owns the timers started while armed. Keep unrelated actor fields
// (including corpse, weapon and script state) out of TIMER_Clear2.
static constexpr const char *arenaTimersJK3MP[] = { "aimDebounce",
													"attackDelay",
													"attacking",
													"attack_dmg",
													"attack_dmg2",
													"attack1_dmg",
													"attack2_dmg",
													"bobaWeaponUntil",
													"chatter",
													"clearGrabbed",
													"infightUntil",
													"wampaGaitUntil",
													"draining",
													"droidsmoketotal",
													"droidspark",
													"duck",
													"enemyLastVisible",
													"eyeDelay",
													"flameTime",
													"flee",
													"forceJumpChasing",
													"gloatTime",
													"gripping",
													"heightChange",
													"syringeDelay",
													"scalpelDelay",
													"interrogator_chatter_at",
													"interrogator_strafe_at",
													"interrogator_attack_at",
													"sentry_strafe_at",
													"sentry_chatter_at",
													"seekerhiss",
													"enemyCheckDebounceTime",

													"standTime",
													"angerNoise",
													"spin",
													"holdLightning",
													"jetRecharge",
													"jumpChaseDebounce",
													"moveback",
													"movecenter",
													"moveforward",
													"moveleft",
													"movenone",
													"moveright",
													"nextAttackDelay",
													"noRetreat",
													"noStrafe",
													"noturn",
													"parryReCalcTime",
													"parryTime",
													"patrolNoise",
													"downTime",
													"runTime",
													"attackDelay2",
													"dyingExplosion",
													"markDeathThink",
													"patrolTime",
													"rageTime",
													"roam",
													"roamTime",
													"shuffleTime",
													"sleepTime",
													"investigateSoundDebounceTime",
													"pauseTime",
													"panic",
													"scoutTime",
													"stand",
													"hideTime",
													"verifyCP",
													"cp_retry",
													"saberLevelDebounce",
													"smoke",
													"stick",
													"strafeLeft",
													"strafeRight",
													"takingPain",
													"taunting",
													"walking",
													"watch",
													"watchTime" };

template<class Dict> inline void ShiftNPCTimersJK3MP( Dict &timers, int deltaMsec ) {
	// Player-state deadlines freeze during pause but do not belong to
	// the NPC behavior timers discarded by TIMER_Clear2.
	static constexpr const char *deadlines[] = { "boonUntil",
												 "ysalamiriUntil",
												 "npcItemTick",
												 "pursuitNext",
												 "surrenderTime",
												 "enemyLastSeenTime",
												 "lastSeenEnemyTime",
												 "lastClearShotTime",
												 "investigateUntil",
												 "squadSpeech",
												 "scriptVelocityUntil",
												 "pushVecTime",
												 "forceHandExtendTime",
												 "dodgeUntil",
												 "weaponUntil",
												 "emplacedTime",
												 "jetPackTime",
												 "force_grip_until",
												 "charmUntil",
												 "mind_trick_until",
												 "shotTime",
												 "aimErrorDebounceTime",
												 "attackDebounceTime",
												 "specialistLookUntil",
												 "specialistAimUntil",
												 "lightningImmuneUntil",
												 "destroyerUntil",
												 "attackButtonUntil",
												 "roarTime" };
	for ( const char *name : deadlines ) {
		int until;
		if ( timers.GetInt( name, "0", until ) && until > 0 ) {
			timers.SetInt( name, mpMatchAddMillisecondsClamped( until, deltaMsec ) );
		}
	}
	for ( const char *name : arenaTimersJK3MP ) {
		int deadline;
		// A present zero is a real time. An absent key must stay absent,
		// otherwise Done2 would fire an attack that was never scheduled.
		if ( timers.GetInt( name, "0", deadline ) && deadline >= 0 ) {
			timers.SetInt( name, mpMatchAddMillisecondsClamped( deadline, deltaMsec ) );
		}
	}
}
}
