// Copyright (C) 2026 JKX
#pragma once

#include "SaberMoveData.h"

namespace jkx {

constexpr bool SaberLockDistance( float distanceSquared ) {
	return distanceSquared >= 64 && distanceSquared <= 6400;
}

// The SP broken-guard and knockaway finishers drop a loose hilt.
// JK2MP keeps the saber equipped, even on a broken parry.
constexpr bool CanDropHeldSaber( bool multiplayer ) {
	return !multiplayer;
}

// Outcast SP WP_SabersCheckLock2 and PM_SaberLockWinAnim/LoseAnim.
enum saberLockPose_t {
	LOCK_NONE,
	LOCK_BF2,
	LOCK_BF1,
	LOCK_CW,
	LOCK_CCW
};

enum saberLockResult_t {
	LOCK_VICTORY,
	LOCK_DRAW,
	LOCK_STALEMATE
};

// WP_SabersCheckLock2 aligns Kyle's grabs like a saber contest, but the
// paired clips advance on their own timers. Neither contestant input nor
// the saved pressure frame has any role in those animations.
constexpr bool RestoreContestFrame( bool matchingPose, bool grab ) {
	return matchingPose && !grab;
}

constexpr bool CanPushOutOfLock( bool grab, bool pull, int rank ) {
	return !grab && !pull && rank >= 3;
}

// WP_SabersCheckLock tests both torso poses at each priority. Its first
// argument is the attacker, including when the defender submitted the trace.
inline saberMoveName_t LockLeadCut( saberMoveName_t first, saberMoveName_t second ) {
	static const saberMoveName_t priority[] = { LS_A_BR2TL, LS_A_BL2TR, LS_A_L2R, LS_A_R2L,
												LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B };
	for ( saberMoveName_t cut : priority ) {
		if ( cut == first || cut == second ) {
			return cut;
		}
	}
	return LS_NONE;
}

// WP_SaberDamageTrace lowers only the tracing special against a master.
inline int ClashPower( int power, bool special, bool master ) {
	return power == 3 && special && master ? 2 : power;
}

// Raven's inclusive draw uses the setting itself for crossed attacks and
// three times that value against a guard. Retain the former MP cvar limits.
constexpr int SaberLockRangeJK3( int value ) {
	return value < 0 ? 0 : value > 32767 ? 32767 : value;
}

constexpr int GuardLockBoundJK3( int value ) {
	return 3 * SaberLockRangeJK3( value ) + 1;
}

// WP_SaberDamageTrace gates active defense only when the swing traced into the guard.
template<class Draw>
inline bool GuardLockEligible( saberMoveName_t guard, int power, int defense, bool swingTraced, bool activeDefense,
							   Draw draw, int chanceBound = 3 ) {
	if ( !DefendingAtClash( guard ) || draw( chanceBound ) != 0 || ( swingTraced && !activeDefense ) ) {
		return false;
	}
	if ( guard == LS_READY && power - defense >= draw( 7 ) - 6 ) {
		return false;
	}
	if ( ( power < 3 && defense > 2 ) || ( power < 2 && defense > 1 ) ) {
		return true;
	}
	return power < 3 && defense > 0 && draw( ( power - defense + 1 ) * 2 + 1 ) == 0;
}

inline const char *LockClip( saberLockPose_t pose ) {
	static const char *const names[] = { "", "BOTH_BF2LOCK", "BOTH_BF1LOCK", "BOTH_CWCIRCLELOCK",
										 "BOTH_CCWCIRCLELOCK" };
	return names[ pose ];
}

inline saberLockPose_t LockPair( saberLockPose_t pose ) {
	switch ( pose ) {
		case LOCK_BF2:
			return LOCK_BF1;
		case LOCK_BF1:
			return LOCK_BF2;
		case LOCK_CW:
			return LOCK_CCW;
		case LOCK_CCW:
			return LOCK_CW;
		default:
			return LOCK_NONE;
	}
}

inline saberLockPose_t LockForCut( saberMoveName_t move, float &fraction ) {
	fraction = 0.5f;
	switch ( move ) {
		case LS_A_T2B:
			return LOCK_BF2;
		case LS_A_BR2TL:
			fraction = 0.85f;
			return LOCK_CW;
		case LS_A_BL2TR:
			fraction = 0.85f;
			return LOCK_CCW;
		case LS_A_R2L:
			fraction = 0.75f;
			return LOCK_CW;
		case LS_A_L2R:
			fraction = 0.75f;
			return LOCK_CCW;
		case LS_A_TR2BL:
			return LOCK_CCW;
		case LS_A_TL2BR:
			return LOCK_CW;
		default:
			return LOCK_NONE;
	}
}

inline int LockStep( saberLockPose_t pose, int strength ) {
	return pose == LOCK_CCW || pose == LOCK_BF2 ? -strength : strength;
}

// PM_SaberLocked resolves a tap before its opponent can reply. The frames
// are offsets in each participant's own animation, which can differ in length.
inline bool AdvanceLockFrame( saberLockPose_t pose, int strength, int frames, int peerFrames, int &frame,
							  int &peerFrame ) {
	if ( strength < 0 ) {
		return false;
	}
	frame += LockStep( pose, strength );
	const bool descending = LockStep( pose, 1 ) < 0;
	const int  remaining  = descending ? frame : frames - frame;
	if ( remaining <= 0 ) {
		return true;
	}
	peerFrame = descending ? remaining : peerFrames - remaining;
	return false;
}

enum lockFinisher_t {
	LOCK_FINISH_NONE,
	LOCK_FINISH_HAND,
	LOCK_FINISH_DISARM
};

// PM_SaberLockBreak evaluates offense before health and the hand strike before disarm.
template<class RandomInt>
lockFinisher_t LockFinisher( saberLockPose_t pose, int offense, int strength, bool player, bool master, int health,
							 RandomInt draw ) {
	if ( pose == LOCK_CCW || 1 + draw( 2 ) >= offense || ( player ? health > 25 : master && health > 50 ) ) {
		return LOCK_FINISH_NONE;
	}
	if ( draw( 26 ) < strength && ( !player || health <= 10 ) ) {
		return LOCK_FINISH_HAND;
	}
	return draw( 11 ) < strength ? LOCK_FINISH_DISARM : LOCK_FINISH_NONE;
}

struct lockRelease_t {
	const char	   *clip;
	saberMoveName_t move;
};

// PM_WeaponLightsaber clears the initiating move when PM_SaberLocked returns true.
// The peer retains the move assigned by PM_SaberLockLoseAnim. Both keep their release clips.
inline lockRelease_t LockRelease( saberLockPose_t pose, saberLockResult_t result, bool winner,
								  lockFinisher_t finisher = LOCK_FINISH_NONE ) {
	const bool broken = result == LOCK_DRAW || ( !winner && result == LOCK_VICTORY );
	switch ( pose ) {
		case LOCK_BF2:
			if ( broken ) {
				return { "BOTH_BF1BREAK", LS_NONE };
			}
			if ( winner && finisher != LOCK_FINISH_NONE ) {
				return { "BOTH_D1_TL___", LS_NONE };
			}
			break;
		case LOCK_BF1:
			if ( broken ) {
				return { "BOTH_KNOCKDOWN4", LS_NONE };
			}
			break;
		case LOCK_CW:
			if ( broken ) {
				return { "BOTH_V1_BL_S1", winner ? LS_NONE : LS_V1_BL };
			}
			return { winner ? "BOTH_CWCIRCLEBREAK" : "BOTH_CCWCIRCLEBREAK", LS_NONE };
		case LOCK_CCW:
			if ( broken ) {
				return { "BOTH_V1_BR_S1", winner ? LS_NONE : LS_V1_BR };
			}
			return { winner ? "BOTH_CCWCIRCLEBREAK" : "BOTH_CWCIRCLEBREAK", LS_NONE };
		default:
			return { "", LS_NONE };
	}
	if ( ( pose == LOCK_BF2 ) == winner ) {
		return { "BOTH_A3_T__B_", winner ? LS_NONE : LS_A_T2B };
	}
	return { "BOTH_K1_S1_T_", winner ? LS_NONE : LS_K1_T_ };
}
}
