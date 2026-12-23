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
													"draining",
													"droidsmoketotal",
													"droidspark",
													"duck",
													"enemyLastVisible",
													"flameTime",
													"flee",
													"forceJumpChasing",
													"gloatTime",
													"gripping",
													"heightChange",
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
													"patrolTime",
													"rageTime",
													"roam",
													"roamTime",
													"saberLevelDebounce",
													"smoke",
													"stick",
													"strafeLeft",
													"strafeRight",
													"takingPain",
													"taunting",
													"walking",
													"watchTime" };

template<class Dict> inline void ShiftNPCTimersJK3MP( Dict &timers, int deltaMsec ) {
	// Script knockback belongs to pm_time, so pause it without adding it
	// to the behavior timers discarded by TIMER_Clear2.
	int until;
	if ( timers.GetInt( "scriptVelocityUntil", "0", until ) && until > 0 ) {
		timers.SetInt( "scriptVelocityUntil", mpMatchAddMillisecondsClamped( until, deltaMsec ) );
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
